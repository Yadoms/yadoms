#include "stdafx.h"
#include "Application.h"
#include "IniFile.h"
#include "service/ServiceManager.h"
#include "logging/LogConfiguration.h"
#include <shared/Log.h>

#include <CLI/CLI.hpp>

#include "Supervisor.h"
#include "RunningInformation.h"
#include "PathProvider.h"
#include <shared/ServiceLocator.h>
#include <shared/process/ApplicationStopHandler.h>
#include <openssl/opensslv.h>
#include <google/protobuf/stubs/common.h>
#include <shared/debug/Debugger.h>

#include "shared/http/Proxy.h"

#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
   template <typename TChar>
   int runApplication(int argc,
                      TChar** argv)
   {
      std::vector<std::string> rawArgs;
      if (argc > 0 && argv != nullptr)
      {
         rawArgs.reserve(static_cast<std::size_t>(argc));
         for (int i = 0; i < argc; ++i)
         {
            if constexpr (std::is_same_v<TChar, wchar_t>)
               rawArgs.push_back(CLI::narrow(argv[i]));
            else
               rawArgs.emplace_back(argv[i]);
         }
      }

      const auto normalizedArgs = CServiceManager::normalizeServiceArguments(rawArgs);
      std::vector<const char*> argPtrs;
      argPtrs.reserve(normalizedArgs.size());
      for (const auto& arg : normalizedArgs)
         argPtrs.push_back(arg.c_str());

      const CYadomsServer app;
      SServiceOptions serviceOptions;
      if (const auto exitCode = app.parseCommandLine(static_cast<int>(argPtrs.size()),
                                                     argPtrs.data(),
                                                     serviceOptions))
      {
         return *exitCode;
      }

      const auto executablePath = CServiceManager::getExecutablePath(
         normalizedArgs.empty() ? nullptr : normalizedArgs[0].c_str());

      return CServiceManager::run(
         serviceOptions,
         executablePath,
         [&executablePath](bool /*isRunningAsService*/,
                           const CServiceManager::NotifyReadyCallback& notifyReady) -> int
         {
            try
            {
               CYadomsServer server;
               server.initialize(executablePath);
               const int exitCode = server.run(executablePath, notifyReady);
               server.uninitialize();
               return exitCode;
            }
            catch (const std::exception& exc)
            {
               std::cerr << exc.what() << "\n";
               return EXIT_FAILURE;
            }
            catch (...)
            {
               std::cerr << "Unknown fatal error\n";
               return EXIT_FAILURE;
            }
         });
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
}

std::optional<int> CYadomsServer::parseCommandLine(int argc,
                                                   const char* const argv[],
                                                   SServiceOptions& serviceOptions) const
{
   CLI::App app("Yadoms command line usage");
   app.set_version_flag("-v,--version", []() { return versionString(); }, "display version");
   _startupOptions->defineOptions(app);
   CServiceManager::defineOptions(app, serviceOptions);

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

void CYadomsServer::initialize(const std::filesystem::path& executablePath)
{
   const auto appDir = executablePath.parent_path();

   // Change the working directory first (e.g. daemon mode sets cwd to '/', Windows SCM sets System32)
   std::filesystem::current_path(appDir);

   // Load configuration from <executableStem>.ini or yadoms.ini next to the executable
   CIniFile iniFile;
   const auto stemIniPath = appDir / (executablePath.stem().string() + ".ini");
   const auto defaultIniPath = appDir / "yadoms.ini";
   if (std::filesystem::exists(stemIniPath))
      iniFile.load(stemIniPath, appDir);
   else if (std::filesystem::exists(defaultIniPath))
      iniFile.load(defaultIniPath, appDir);

   _startupOptions->loadFromConfiguration([&iniFile](const std::string& key) -> std::optional<std::string>
   {
      return iniFile.get(key);
   });

   _pathProvider = boost::make_shared<CPathProvider>(_startupOptions);
   _logConfiguration = boost::make_shared<logging::CLogConfiguration>(_startupOptions->getLogLevel(),
                                                                      _pathProvider->logsPath());

   // Define proxy settings as early as possible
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

void CYadomsServer::uninitialize() const
{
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

int CYadomsServer::run(const std::filesystem::path& executablePath,
                       const CServiceManager::NotifyReadyCallback& notifyReady) const
{
   try
   {
      enum
      {
         kApplicationFullyStopped = shared::event::kUserFirstId
      };
      auto stoppedEventHandler = boost::make_shared<shared::event::CEventHandler>();

      auto runningInformation = boost::make_shared<CRunningInformation>(executablePath.string(),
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

      // Register services in serviceLocator
      shared::CServiceLocator::instance().push<const startupOptions::IStartupOptions>(_startupOptions);
      shared::CServiceLocator::instance().push<IRunningInformation>(runningInformation);

      // Configure stop handler (Windows SCM stop is handled directly by CServiceManager)
      enum
      {
         kTerminationRequested = shared::event::kUserFirstId
      };
      auto stopRequestEventHandler = boost::make_shared<shared::event::CEventHandler>();
      auto stopHandler = boost::make_shared<shared::process::CApplicationStopHandler>(false);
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

      {
         CSupervisor supervisor(_pathProvider,
                                YadomsVersion);

         if (notifyReady)
            notifyReady();

         //
         // Yadoms is running
         //

         // Wait for stop
         YADOMS_LOG(debug) << "Yadoms is running";
         while (stopRequestEventHandler->waitForEvents() != kTerminationRequested)
            YADOMS_LOG(warning) << "Wrong application stop event received : " << stopRequestEventHandler->getEventId();

         YADOMS_LOG(information) << "Receive termination request : ask supervisor to stop...";
      }
      YADOMS_LOG(debug) << "Supervisor stopped";

      YADOMS_LOG(information) << "Yadoms is stopped";
      stoppedEventHandler->postEvent(kApplicationFullyStopped);
      return EXIT_SUCCESS;
   }
   catch (...)
   {
      return EXIT_FAILURE;
   }
}
