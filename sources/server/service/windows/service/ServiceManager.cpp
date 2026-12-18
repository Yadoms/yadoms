#include "stdafx.h"
#include "ServiceManager.h"

#include <CLI/CLI.hpp>
#include <shared/process/SoftwareStop.h>

#include <windows.h>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

namespace
{
   std::wstring utf8ToWide(const std::string& utf8)
   {
      if (utf8.empty())
         return {};
      const int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
      if (sizeNeeded <= 0)
         return {};
      std::wstring wide(static_cast<std::size_t>(sizeNeeded), L'\0');
      MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wide.data(), sizeNeeded);
      return wide;
   }

   std::string formatWinError(DWORD err)
   {
      LPSTR msgBuf = nullptr;
      const DWORD len = FormatMessageA(
         FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
         nullptr,
         err,
         MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
         reinterpret_cast<LPSTR>(&msgBuf),
         0,
         nullptr);
      std::string result = (len > 0 && msgBuf != nullptr)
                              ? std::string(msgBuf, len)
                              : ("Windows error " + std::to_string(err));
      if (msgBuf != nullptr)
         LocalFree(msgBuf);
      while (!result.empty() && (result.back() == '\r' || result.back() == '\n'))
         result.pop_back();
      return result;
   }

   class CScHandle final
   {
   public:
      explicit CScHandle(SC_HANDLE handle = nullptr)
         : _handle(handle)
      {
      }

      CScHandle(const CScHandle&) = delete;
      CScHandle& operator=(const CScHandle&) = delete;

      ~CScHandle()
      {
         if (_handle != nullptr)
            CloseServiceHandle(_handle);
      }

      SC_HANDLE get() const { return _handle; }
      explicit operator bool() const { return _handle != nullptr; }

   private:
      SC_HANDLE _handle;
   };

   // Windows Service Control Manager state
   std::mutex g_serviceStatusMutex;
   SERVICE_STATUS g_serviceStatus{};
   SERVICE_STATUS_HANDLE g_serviceStatusHandle = nullptr;
   std::wstring g_serviceName;
   CServiceManager::RunCallback g_runCallback;
   int g_serviceExitCode = EXIT_SUCCESS;

   void WINAPI serviceCtrlHandler(DWORD control)
   {
      switch (control)
      {
      case SERVICE_CONTROL_STOP:
      case SERVICE_CONTROL_SHUTDOWN:
         {
            {
               std::lock_guard<std::mutex> lock(g_serviceStatusMutex);
               g_serviceStatus.dwCurrentState = SERVICE_STOP_PENDING;
               g_serviceStatus.dwControlsAccepted = 0;
               g_serviceStatus.dwCheckPoint = 1;
               g_serviceStatus.dwWaitHint = 30000;
               SetServiceStatus(g_serviceStatusHandle, &g_serviceStatus);
            }
            // Trigger graceful stop asynchronously so SCM control handler returns immediately
            std::thread([]()
            {
               shared::process::CSoftwareStop::stop();
            }).detach();
            break;
         }
      case SERVICE_CONTROL_INTERROGATE:
         {
            std::lock_guard<std::mutex> lock(g_serviceStatusMutex);
            SetServiceStatus(g_serviceStatusHandle, &g_serviceStatus);
            break;
         }
      default:
         break;
      }
   }

   void WINAPI serviceMain(DWORD /*argc*/,
                           LPWSTR* /*argv*/)
   {
      g_serviceStatusHandle = RegisterServiceCtrlHandlerW(g_serviceName.c_str(), serviceCtrlHandler);
      if (g_serviceStatusHandle == nullptr)
      {
         g_serviceExitCode = EXIT_FAILURE;
         return;
      }

      {
         std::lock_guard<std::mutex> lock(g_serviceStatusMutex);
         g_serviceStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
         g_serviceStatus.dwCurrentState = SERVICE_START_PENDING;
         g_serviceStatus.dwControlsAccepted = 0;
         g_serviceStatus.dwWin32ExitCode = NO_ERROR;
         g_serviceStatus.dwServiceSpecificExitCode = 0;
         g_serviceStatus.dwCheckPoint = 1;
         g_serviceStatus.dwWaitHint = 30000;
         SetServiceStatus(g_serviceStatusHandle, &g_serviceStatus);
      }

      const auto notifyReady = []()
      {
         std::lock_guard<std::mutex> lock(g_serviceStatusMutex);
         g_serviceStatus.dwCurrentState = SERVICE_RUNNING;
         g_serviceStatus.dwControlsAccepted = SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN;
         g_serviceStatus.dwCheckPoint = 0;
         g_serviceStatus.dwWaitHint = 0;
         SetServiceStatus(g_serviceStatusHandle, &g_serviceStatus);
      };

      g_serviceExitCode = g_runCallback ? g_runCallback(true, notifyReady) : EXIT_FAILURE;

      {
         std::lock_guard<std::mutex> lock(g_serviceStatusMutex);
         g_serviceStatus.dwCurrentState = SERVICE_STOPPED;
         g_serviceStatus.dwControlsAccepted = 0;
         g_serviceStatus.dwCheckPoint = 0;
         g_serviceStatus.dwWaitHint = 0;
         if (g_serviceExitCode != EXIT_SUCCESS)
         {
            g_serviceStatus.dwWin32ExitCode = ERROR_SERVICE_SPECIFIC_ERROR;
            g_serviceStatus.dwServiceSpecificExitCode = static_cast<DWORD>(g_serviceExitCode);
         }
         else
         {
            g_serviceStatus.dwWin32ExitCode = NO_ERROR;
            g_serviceStatus.dwServiceSpecificExitCode = 0;
         }
         SetServiceStatus(g_serviceStatusHandle, &g_serviceStatus);
      }
   }

   int registerWindowsService(const std::filesystem::path& executablePath,
                              const SServiceOptions& options)
   {
      const auto serviceName = executablePath.stem().wstring();
      const auto displayName = options.displayName.empty()
                                  ? serviceName
                                  : utf8ToWide(options.displayName);
      const auto binaryPath = L"\"" + executablePath.wstring() + L"\"";

      DWORD startType = SERVICE_DEMAND_START;
      auto startupLower = options.startup;
      std::transform(startupLower.begin(), startupLower.end(), startupLower.begin(),
                     [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
      if (startupLower == "automatic")
         startType = SERVICE_AUTO_START;
      else if (startupLower == "disabled")
         startType = SERVICE_DISABLED;

      const CScHandle scm(OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CREATE_SERVICE));
      if (!scm)
      {
         std::cerr << "Failed to open Service Control Manager: " << formatWinError(GetLastError()) << "\n";
         return EXIT_FAILURE;
      }

      const CScHandle service(CreateServiceW(
         scm.get(),
         serviceName.c_str(),
         displayName.c_str(),
         SERVICE_ALL_ACCESS,
         SERVICE_WIN32_OWN_PROCESS,
         startType,
         SERVICE_ERROR_NORMAL,
         binaryPath.c_str(),
         nullptr,
         nullptr,
         nullptr,
         nullptr,
         nullptr));
      if (!service)
      {
         std::cerr << "Failed to register service: " << formatWinError(GetLastError()) << "\n";
         return EXIT_FAILURE;
      }

      if (!options.description.empty())
      {
         auto descWide = utf8ToWide(options.description);
         SERVICE_DESCRIPTIONW sd{};
         sd.lpDescription = descWide.data();
         ChangeServiceConfig2W(service.get(), SERVICE_CONFIG_DESCRIPTION, &sd);
      }

      std::cout << "Service '" << executablePath.stem().string() << "' registered successfully.\n";
      return EXIT_SUCCESS;
   }

   int unregisterWindowsService(const std::filesystem::path& executablePath)
   {
      const auto serviceName = executablePath.stem().wstring();

      const CScHandle scm(OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT));
      if (!scm)
      {
         std::cerr << "Failed to open Service Control Manager: " << formatWinError(GetLastError()) << "\n";
         return EXIT_FAILURE;
      }

      const CScHandle service(OpenServiceW(scm.get(), serviceName.c_str(), DELETE));
      if (!service)
      {
         std::cerr << "Failed to open service '" << executablePath.stem().string()
                   << "': " << formatWinError(GetLastError()) << "\n";
         return EXIT_FAILURE;
      }

      if (!DeleteService(service.get()))
      {
         std::cerr << "Failed to unregister service: " << formatWinError(GetLastError()) << "\n";
         return EXIT_FAILURE;
      }

      std::cout << "Service '" << executablePath.stem().string() << "' unregistered successfully.\n";
      return EXIT_SUCCESS;
   }
} // namespace

void CServiceManager::defineOptions(CLI::App& app,
                                    SServiceOptions& options)
{
   app.add_flag("--registerService", options.registerService, "Register Yadoms as a Windows service");
   app.add_flag("--unregisterService", options.unregisterService, "Unregister the Yadoms Windows service");
   app.add_option("--displayName", options.displayName, "Display name for Windows service registration")
      ->type_name("name");
   app.add_option("--description", options.description, "Description for Windows service registration")
      ->type_name("text");
   app.add_option("--startup", options.startup, "Startup mode for Windows service (manual, automatic, disabled)")
      ->type_name("mode")
      ->check(CLI::IsMember(std::set<std::string>{"manual", "automatic", "disabled"}, CLI::ignore_case));
}

std::vector<std::string> CServiceManager::normalizeServiceArguments(const std::vector<std::string>& args)
{
   return service::normalizeServiceArguments(args);
}

std::filesystem::path CServiceManager::getExecutablePath(const char* argv0)
{
   std::vector<wchar_t> buffer(MAX_PATH, L'\0');
   for (;;)
   {
      const DWORD len = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
      if (len == 0)
         break;
      if (len < buffer.size() - 1)
         return std::filesystem::path(std::wstring(buffer.data(), len));
      buffer.resize(buffer.size() * 2, L'\0');
   }
   return argv0 != nullptr ? std::filesystem::path(argv0) : std::filesystem::current_path();
}

int CServiceManager::run(const SServiceOptions& options,
                         const std::filesystem::path& executablePath,
                         const RunCallback& runCallback)
{
   if (options.registerService)
      return registerWindowsService(executablePath, options);

   if (options.unregisterService)
      return unregisterWindowsService(executablePath);

   g_serviceName = executablePath.stem().wstring();
   g_runCallback = runCallback;
   g_serviceExitCode = EXIT_SUCCESS;

   SERVICE_TABLE_ENTRYW dispatchTable[] = {
      {g_serviceName.data(), serviceMain},
      {nullptr, nullptr}
   };

   if (StartServiceCtrlDispatcherW(dispatchTable))
      return g_serviceExitCode;

   const DWORD err = GetLastError();
   if (err == ERROR_FAILED_SERVICE_CONTROLLER_CONNECT)
   {
      // Not started by Windows SCM: run as normal console application
      return runCallback ? runCallback(false, []() {}) : EXIT_FAILURE;
   }

   std::cerr << "StartServiceCtrlDispatcher failed: " << formatWinError(err) << "\n";
   return EXIT_FAILURE;
}
