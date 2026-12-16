#include "stdafx.h"
#include "Application.h"
#include "logging/LogConfiguration.h"
#include <shared/Log.h>

#include <CLI/CLI.hpp>
#include <Poco/Net/HTTPStreamFactory.h>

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
   int runApplication(int argc, TChar** argv)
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
int wmain(int argc, wchar_t** argv)
{
   return runApplication(argc, argv);
}
#else
int main(int argc, char** argv)
{
   return runApplication(argc, argv);
}
#endif

static const shared::versioning::CSemVer YadomsVersion(YADOMS_VERSION);


CYadomsServer::CYadomsServer()
   : m_startupOptions(boost::make_shared<startupOptions::CStartupOptions>(config()))
{
   //define unixstyle for command line parsing
   //so in Windows platform we use --option and -o for options (instead of /option)
   setUnixOptions(true);
}

std::optional<int> CYadomsServer::parseCommandLine(int argc, const char* const argv[]) const
{
   CLI::App app("Yadoms command line usage");
   app.set_version_flag("-v,--version", []() { return versionString(); }, "display version");
   m_startupOptions->defineOptions(app);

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
std::optional<int> CYadomsServer::parseCommandLine(int argc, const wchar_t* const argv[]) const
{
   CLI::App app("Yadoms command line usage");
   app.set_version_flag("-v,--version", []() { return versionString(); }, "display version");
   m_startupOptions->defineOptions(app);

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

   //first of of all, change the working dir
   //in daemon mode, poco change dir to '/', (path provider create logs, data, dirs => so fails if working dir is '/')
   const std::filesystem::path workingDir(config().getString("application.path"));
   current_path(workingDir.parent_path());

   m_pathProvider = boost::make_shared<CPathProvider>(m_startupOptions);
   m_logConfiguration = boost::make_shared<logging::CLogConfiguration>(m_startupOptions->getLogLevel(),
                                                                       m_pathProvider->logsPath());

   //define proxy settings as earlier possible
   setupProxy();
   Poco::Net::HTTPStreamFactory::registerFactory();
}

void CYadomsServer::setupProxy() const
{
   if (!m_startupOptions->getProxyHost())
      return;

   const auto host = m_startupOptions->getProxyHost().value();
   const auto port = m_startupOptions->getProxyPort()
      ? m_startupOptions->getProxyPort().value()
      : shared::http::CProxy::kUseProxyDefaultPort;
   const auto username = m_startupOptions->getProxyUsername()
      ? m_startupOptions->getProxyUsername().value()
      : std::string();
   const auto password = m_startupOptions->getProxyPassword()
      ? m_startupOptions->getProxyPassword().value()
      : std::string();
   const auto bypassRegex = m_startupOptions->getProxyBypass()
      ? m_startupOptions->getProxyBypass().value()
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
      m_runningInformation = boost::make_shared<CRunningInformation>(executablePath,
                                                                     YadomsVersion);

      YADOMS_LOG_CONFIGURE("Main")

      YADOMS_LOG(information) << "\n********************************************************************";
      YADOMS_LOG(information) << "Yadoms " << YadomsVersion << " is starting";
      YADOMS_LOG(information) << "********************************************************************";
      if (m_startupOptions->getDeveloperMode())
      {
         YADOMS_LOG(information) << "** !! Developer Mode Enabled !! **";
         YADOMS_LOG(information) << "********************************************************************";
      }

      YADOMS_LOG(information) << "Startup options :";
      YADOMS_LOG(information) << "\tLog level = " << m_startupOptions->getLogLevel();
      YADOMS_LOG(information) << "\tLog path = " << m_startupOptions->getLogPath();
      YADOMS_LOG(information) << "\tWeb server port number = " << m_startupOptions->getWebServerPortNumber();
      YADOMS_LOG(information) << "\tSSL activated = " << m_startupOptions->getIsWebServerUseHttps();
      YADOMS_LOG(information) << "\tSSL Web server port number = " << m_startupOptions->getSslWebServerPortNumber();
      YADOMS_LOG(information) << "\tWeb server ip = " << m_startupOptions->getWebServerIpAddress();
      YADOMS_LOG(information) << "\tWeb server path = " << m_startupOptions->getWebServerInitialPath();
      YADOMS_LOG(information) << "\tDatabase engine = " << m_startupOptions->getDatabaseEngine();

      switch (m_startupOptions->getDatabaseEngine())
      {
      case startupOptions::EDatabaseEngine::kSqliteValue:
         YADOMS_LOG(information) << "\t\tSqlite Database path = " << m_startupOptions->getDatabaseSqliteFile();
         break;
      case startupOptions::EDatabaseEngine::kPostgresqlValue:
         YADOMS_LOG(information) << "\t\tPostgresql host = " << m_startupOptions->getDatabasePostgresqlHost() << ":"
            << m_startupOptions->getDatabasePostgresqlPort();
         YADOMS_LOG(information) << "\t\tPostgresql database = " << m_startupOptions->getDatabasePostgresqlDbName();
         YADOMS_LOG(information) << "\t\tPostgresql login = " << m_startupOptions->getDatabasePostgresqlLogin();
         break;
      default:
         YADOMS_LOG(error) << "\t\tUnsupported database engine" << m_startupOptions->getDatabaseEngine();
         break;
      }

      if (m_startupOptions->getNoPasswordFlag())
         YADOMS_LOG(information) << "\tnoPassword = true";
      YADOMS_LOG(information) << "********************************************************************";

      //register Services in serviceLocator
      shared::CServiceLocator::instance().push<const startupOptions::IStartupOptions>(m_startupOptions);
      shared::CServiceLocator::instance().push<IRunningInformation>(m_runningInformation);

      //configure the Poco ErrorHandler
      CErrorHandler eh;
      const auto oldErrorHandler = Poco::ErrorHandler::set(&eh);

      //configure stop handler
      enum
      {
         kTerminationRequested = shared::event::kUserFirstId
      };
      auto stopRequestEventHandler = boost::make_shared<shared::event::CEventHandler>();
      auto stopHandler = boost::make_shared<shared::process::CApplicationStopHandler>(
         m_startupOptions->getIsRunningAsService());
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
      CSupervisor supervisor(m_pathProvider,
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
