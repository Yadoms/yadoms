#include "stdafx.h"
#include "Application.h"
#include "logging/LogConfiguration.h"
#include <shared/Log.h>

#include <CLI/CLI.hpp>

#include "Supervisor.h"
#include "ErrorHandler.h"
#include "RunningInformation.h"
#include "PathProvider.h"
#include <shared/ServiceLocator.h>
#include <shared/process/ApplicationStopHandler.h>
#include <openssl/opensslv.h>
#include <google/protobuf/stubs/common.h>
#include <shared/debug/Debugger.h>

#include "shared/http/Proxy.h"

namespace
{
   bool isPocoServerOptionWithArg(const std::string& arg)
   {
      static const std::vector<std::string> OptionsWithArg = {
         "--pidfile",
         "--umask",
         "--displayName",
         "--description",
         "--startup"
      };
      for (const auto& opt : OptionsWithArg)
      {
         if (arg == opt)
            return true;
      }
      return false;
   }

   bool isPocoServerOption(const std::string& arg)
   {
      if (arg == "--daemon" || arg == "--registerService" || arg == "--unregisterService")
         return true;
      static const std::vector<std::string> Prefixes = {
         "--pidfile=", "--pidfile:",
         "--umask=", "--umask:",
         "--displayName=", "--displayName:",
         "--description=", "--description:",
         "--startup=", "--startup:"
      };
      for (const auto& prefix : Prefixes)
      {
         if (arg.rfind(prefix, 0) == 0)
            return true;
      }
      return false;
   }

   template <typename TChar>
   int runApplication(int argc,
                      TChar** argv)
   {
      std::vector<TChar*> pocoArgs;
      std::vector<const TChar*> yadomsArgs;

      if (argc > 0 && argv != nullptr)
      {
         pocoArgs.push_back(argv[0]);
         yadomsArgs.push_back(argv[0]);

         for (int i = 1; i < argc; ++i)
         {
            std::string arg;
            if constexpr (std::is_same_v<TChar, wchar_t>)
               arg = CLI::narrow(argv[i]);
            else
               arg = argv[i];

            if (isPocoServerOptionWithArg(arg))
            {
               pocoArgs.push_back(argv[i]);
               if (i + 1 < argc)
                  pocoArgs.push_back(argv[++i]);
            }
            else if (isPocoServerOption(arg))
            {
               pocoArgs.push_back(argv[i]);
            }
            else
            {
               yadomsArgs.push_back(argv[i]);
            }
         }
      }

      try
      {
         CYadomsServer app;
         if (const auto exitCode = app.parseCommandLine(static_cast<int>(yadomsArgs.size()), yadomsArgs.data()))
            return *exitCode;

         return app.run(static_cast<int>(pocoArgs.size()), pocoArgs.data());
      }
      catch (const Poco::Exception& exc)
      {
         std::cerr << exc.displayText() << "\n";
         return Poco::Util::Application::EXIT_SOFTWARE;
      }
   }
} // namespace

#ifdef _WIN32
int wmain(int argc,
          wchar_t** argv)
{
   return runApplication(argc, argv);
}
#else
int main(int argc,
         char** argv)
{
   return runApplication(argc, argv);
}
#endif

static const shared::versioning::CSemVer YadomsVersion(YADOMS_VERSION);


CYadomsServer::CYadomsServer()
   : _startupOptions(boost::make_shared<startupOptions::CStartupOptions>())
{
   //define unixstyle for command line parsing
   //so in Windows platform we use --option and -o for options (instead of /option)
   setUnixOptions(true);
}

std::optional<int> CYadomsServer::parseCommandLine(int argc,
                                                   const char* const argv[]) const
{
   CLI::App app("Yadoms command line usage");
   app.set_version_flag("-v,--version", []() { return versionString(); }, "display version");
   _startupOptions->defineOptions(app);

   try
   {
      app.parse(argc, argv);
   }
   catch (const CLI::ParseError& e)
   {
      return app.exit(e);
   }
   return std::nullopt;
}

#ifdef _WIN32
std::optional<int> CYadomsServer::parseCommandLine(int argc,
                                                   const wchar_t* const argv[]) const
{
   CLI::App app("Yadoms command line usage");
   app.set_version_flag("-v,--version", []() { return versionString(); }, "display version");
   _startupOptions->defineOptions(app);

   try
   {
      app.parse(argc, argv);
   }
   catch (const CLI::ParseError& e)
   {
      return app.exit(e);
   }
   return std::nullopt;
}
#endif

void CYadomsServer::initialize(Application& self)
{
   //[START] INITIALIZE POCO; DO NOT EDIT THIS CODE
   loadConfiguration(); // load default configuration files, if present
   ServerApplication::initialize(self);
   //[END] INITIALIZE POCO; DO NOT EDIT THIS CODE

   //Do application initialization from here...
   _startupOptions->loadFromConfiguration([this](const std::string& key) -> std::optional<std::string>
   {
      if (config().has(key))
         return config().getString(key);
      return std::nullopt;
   });

   //first of of all, change the working dir
   //in daemon mode, poco change dir to '/', (path provider create logs, data, dirs => so fails if working dir is '/')
   const std::filesystem::path workingDir(config().getString("application.path"));
   current_path(workingDir.parent_path());

   _pathProvider = boost::make_shared<CPathProvider>(_startupOptions);
   _logConfiguration = boost::make_shared<logging::CLogConfiguration>(_startupOptions->getLogLevel(),
                                                                      _pathProvider->logsPath());

   //define proxy settings as earlier possible
   setupProxy();
}

void CYadomsServer::setupProxy() const
{
   if (!_startupOptions->getProxyHost())
      return;

   const auto host = _startupOptions->getProxyHost().value();
   const auto port = _startupOptions->getProxyPort()
                        ? _startupOptions->getProxyPort().value()
                        : shared::http::CProxy::kUseProxyDefaultPort;
   const auto username = _startupOptions->getProxyUsername()
                            ? _startupOptions->getProxyUsername().value()
                            : std::string();
   const auto password = _startupOptions->getProxyPassword()
                            ? _startupOptions->getProxyPassword().value()
                            : std::string();
   const auto bypassRegex = _startupOptions->getProxyBypass()
                               ? _startupOptions->getProxyBypass().value()
                               : std::string();
   shared::http::CProxy::setGlobalProxyConfig(host,
                                              port,
                                              username,
                                              password,
                                              bypassRegex);
}

void CYadomsServer::uninitialize()
{
   ServerApplication::uninitialize();
   std::cout << "Yadoms is stopped\n";
}

std::string CYadomsServer::versionString()
{
   std::ostringstream oss;
   oss << "Yadoms version " << YadomsVersion << "\n"
      << "Libraries: \n"
      << "    boost: " << (BOOST_VERSION / 100000) << "." << ((BOOST_VERSION / 100) % 1000) << "." << (BOOST_VERSION % 100) << "\n"
      << "    " << OPENSSL_VERSION_TEXT << "\n"
      << "    protobuf: " << GOOGLE_PROTOBUF_VERSION_SUFFIX << " " << google::protobuf::internal::VersionString(GOOGLE_PROTOBUF_VERSION);
   return oss.str();
}

int CYadomsServer::main(const ArgVec&)
{
   try
   {
      enum
      {
         kApplicationFullyStopped = shared::event::kUserFirstId
      };
      auto stoppedEventHandler = boost::make_shared<shared::event::CEventHandler>();

      auto executablePath = config().getString("application.path");
      _runningInformation = boost::make_shared<CRunningInformation>(executablePath,
                                                                    YadomsVersion);

      YADOMS_LOG_CONFIGURE("Main")

      YADOMS_LOG(information) << "\n********************************************************************";
      YADOMS_LOG(information) << "Yadoms " << YadomsVersion << " is starting";
      YADOMS_LOG(information) << "********************************************************************";
      if (_startupOptions->getDeveloperMode())
      {
         YADOMS_LOG(information) << "** !! Developer Mode Enabled !! **";
         YADOMS_LOG(information) << "********************************************************************";
      }

      YADOMS_LOG(information) << "Startup options :";
      YADOMS_LOG(information) << "\tLog level = " << _startupOptions->getLogLevel();
      YADOMS_LOG(information) << "\tLog path = " << _startupOptions->getLogPath();
      YADOMS_LOG(information) << "\tWeb server port number = " << _startupOptions->getWebServerPortNumber();
      YADOMS_LOG(information) << "\tSSL activated = " << _startupOptions->getIsWebServerUseHttps();
      YADOMS_LOG(information) << "\tSSL Web server port number = " << _startupOptions->getSslWebServerPortNumber();
      YADOMS_LOG(information) << "\tWeb server ip = " << _startupOptions->getWebServerIpAddress();
      YADOMS_LOG(information) << "\tWeb server path = " << _startupOptions->getWebServerInitialPath();
      YADOMS_LOG(information) << "\tDatabase engine = " << _startupOptions->getDatabaseEngine();

      switch (_startupOptions->getDatabaseEngine())
      {
      case startupOptions::EDatabaseEngine::kSqliteValue:
         YADOMS_LOG(information) << "\t\tSqlite Database path = " << _startupOptions->getDatabaseSqliteFile();
         break;
      case startupOptions::EDatabaseEngine::kPostgresqlValue:
         YADOMS_LOG(information) << "\t\tPostgresql host = " << _startupOptions->getDatabasePostgresqlHost() << ":"
            << _startupOptions->getDatabasePostgresqlPort();
         YADOMS_LOG(information) << "\t\tPostgresql database = " << _startupOptions->getDatabasePostgresqlDbName();
         YADOMS_LOG(information) << "\t\tPostgresql login = " << _startupOptions->getDatabasePostgresqlLogin();
         break;
      default:
         YADOMS_LOG(error) << "\t\tUnsupported database engine" << _startupOptions->getDatabaseEngine();
         break;
      }

      if (_startupOptions->getNoPasswordFlag())
         YADOMS_LOG(information) << "\tnoPassword = true";
      YADOMS_LOG(information) << "********************************************************************";

      //register Services in serviceLocator
      shared::CServiceLocator::instance().push<const startupOptions::IStartupOptions>(_startupOptions);
      shared::CServiceLocator::instance().push<IRunningInformation>(_runningInformation);

      //configure the Poco ErrorHandler
      CErrorHandler eh;
      const auto oldErrorHandler = Poco::ErrorHandler::set(&eh);

      //configure stop handler
      enum
      {
         kTerminationRequested = shared::event::kUserFirstId
      };
      auto stopRequestEventHandler = boost::make_shared<shared::event::CEventHandler>();
      auto stopHandler = boost::make_shared<shared::process::CApplicationStopHandler>(_startupOptions->getIsRunningAsService());
      stopHandler->setApplicationStopHandler([stopRequestEventHandler, stoppedEventHandler]() -> bool
      {
         // Ask for application stop and wait for application full stop
         YADOMS_LOG(debug) << "Receive termination request";
         stopRequestEventHandler->postEvent(kTerminationRequested);
         const auto stopSuccess = stoppedEventHandler->waitForEvents(
            shared::debug::CDebugger::isAvailable()
               ? boost::posix_time::time_duration(boost::date_time::pos_infin)
               : boost::posix_time::seconds(30)) == kApplicationFullyStopped;
         if (!stopSuccess)
            YADOMS_LOG(error) << "Fail to wait the app end event";
         return stopSuccess;
      });

      //create supervisor
      CSupervisor supervisor(_pathProvider,
                             YadomsVersion);
      Poco::Thread supervisorThread("Supervisor");
      supervisorThread.start(supervisor);

      //
      // Yadoms is running
      //

      // Wait for stop
      YADOMS_LOG(debug) << "Yadoms is running";
      while (stopRequestEventHandler->waitForEvents() != kTerminationRequested)
      {
         YADOMS_LOG(warning) << "Wrong application stop event received : " << stopRequestEventHandler->getEventId();
      }

      YADOMS_LOG(information) << "Receive termination request : ask supervisor to stop...";
      supervisor.requestToStop();
      supervisorThread.join();
      YADOMS_LOG(debug) << "Supervisor stopped";

      //restore Poco ErrorHandler
      Poco::ErrorHandler::set(oldErrorHandler);

      YADOMS_LOG(information) << "Yadoms is stopped";
      stoppedEventHandler->postEvent(kApplicationFullyStopped);
      return EXIT_OK;
   }
   catch (...)
   {
      return EXIT_FAILURE;
   }
}
