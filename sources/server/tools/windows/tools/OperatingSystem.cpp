#include "stdafx.h"
#include "OperatingSystem.h"
#include <windows.h>
#include <sstream>
#include <shared/exception/Exception.hpp>
#include <boost/asio/system_executor.hpp>
#include <boost/process/environment.hpp>

namespace tools
{
   namespace
   {
      OSVERSIONINFOEXW getWindowsVersionInfo()
      {
         OSVERSIONINFOEXW vi{};
         vi.dwOSVersionInfoSize = sizeof(vi);

         using RtlGetVersionPtr = LONG(WINAPI*)(OSVERSIONINFOEXW*);
         const auto ntdll = GetModuleHandleW(L"ntdll.dll");
         if (ntdll)
         {
            const auto rtlGetVersion = reinterpret_cast<RtlGetVersionPtr>(GetProcAddress(ntdll, "RtlGetVersion"));
            if (rtlGetVersion && rtlGetVersion(&vi) == 0)
               return vi;
         }

         GetVersionExW(reinterpret_cast<OSVERSIONINFOW*>(&vi));
         return vi;
      }
   }

   bool COperatingSystem::shutdown(bool andRestart)
   {
      auto success = false;
      UINT exitWindowsFlags = EWX_FORCE | (andRestart ? EWX_REBOOT : EWX_SHUTDOWN);

      // This function opens the access token associated with a process.
      HANDLE handle;
      if (OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &handle))
      {
         // This function retrieves the locally unique identifier (LUID) used on a specified system to locally represent the specified privilege name.
         TOKEN_PRIVILEGES privileges = {0};
         privileges.PrivilegeCount = 1;
         privileges.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
         if (LookupPrivilegeValue(NULL, SE_SHUTDOWN_NAME, &privileges.Privileges[0].Luid))
         {
            // This function enables or disables privileges in the specified access token.
            // Enabling or disabling privileges in an access token requires TOKEN_ADJUST_PRIVILEGES access.
            DWORD length = 0;
            if (AdjustTokenPrivileges(handle, FALSE, &privileges, 0, NULL, &length))
            {
               // Shuts down the system and reboots.
               // Shuts down the system to a point at which it is safe to turn off the power.
               // All file buffers have been flushed to disk, and all running processes have stopped. 
               if (ExitWindowsEx(exitWindowsFlags, 0))
                  success = true;
            }
         }
         CloseHandle(handle);
      }

      if (!success)
         ExitWindowsEx(exitWindowsFlags, 0);

      return success;
   }

   std::string COperatingSystem::getName()
   {
      return "windows";
   }

   shared::versioning::CSemVer COperatingSystem::getVersion()
   {
      OSVERSIONINFO osvi;
      ZeroMemory(&osvi, sizeof(OSVERSIONINFO));
      osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFO);
      if (GetVersionEx(&osvi) == 0)
         throw shared::exception::CException("Unable to get OS version");

      shared::versioning::CSemVer version(osvi.dwMajorVersion, osvi.dwMinorVersion, osvi.dwBuildNumber);
      return version;
   }

   std::string COperatingSystem::getOsName()
   {
      const auto vi = getWindowsVersionInfo();
      switch (vi.dwPlatformId)
      {
      case VER_PLATFORM_WIN32s:
         return "Windows 3.x";
      case VER_PLATFORM_WIN32_WINDOWS:
         return vi.dwMinorVersion == 0 ? "Windows 95" : "Windows 98";
      case VER_PLATFORM_WIN32_NT:
         return "Windows NT";
      default:
         return "Unknown";
      }
   }

   std::string COperatingSystem::getOsDisplayName()
   {
      const auto vi = getWindowsVersionInfo();
      switch (vi.dwMajorVersion)
      {
      case 10:
         if (vi.dwMinorVersion == 0)
         {
            if (vi.wProductType == VER_NT_WORKSTATION)
            {
               if (vi.dwBuildNumber >= 22000)
                  return "Windows 11";
               return "Windows 10";
            }
            if (vi.dwBuildNumber >= 26100)
               return "Windows Server 2025";
            if (vi.dwBuildNumber >= 20348)
               return "Windows Server 2022";
            if (vi.dwBuildNumber >= 17763)
               return "Windows Server 2019";
            return "Windows Server 2016";
         }
         break;
      case 6:
         switch (vi.dwMinorVersion)
         {
         case 3:
            return vi.wProductType == VER_NT_WORKSTATION ? "Windows 8.1" : "Windows Server 2012 R2";
         case 2:
            return vi.wProductType == VER_NT_WORKSTATION ? "Windows 8" : "Windows Server 2012";
         case 1:
            return vi.wProductType == VER_NT_WORKSTATION ? "Windows 7" : "Windows Server 2008 R2";
         case 0:
            return vi.wProductType == VER_NT_WORKSTATION ? "Windows Vista" : "Windows Server 2008";
         default:
            break;
         }
         break;
      case 5:
         switch (vi.dwMinorVersion)
         {
         case 2:
            return "Windows Server 2003/Windows Server 2003 R2";
         case 1:
            return "Windows XP";
         case 0:
            return "Windows 2000";
         default:
            break;
         }
         break;
      default:
         break;
      }
      return getOsName();
   }

   std::string COperatingSystem::getOsVersion()
   {
      const auto vi = getWindowsVersionInfo();
      std::ostringstream str;
      str << vi.dwMajorVersion << "." << vi.dwMinorVersion << " (Build " << (vi.dwBuildNumber & 0xFFFF);
      if (vi.szCSDVersion[0] != L'\0')
      {
         const int size = WideCharToMultiByte(CP_UTF8, 0, vi.szCSDVersion, -1, nullptr, 0, nullptr, nullptr);
         if (size > 1)
         {
            std::string csd(size - 1, '\0');
            WideCharToMultiByte(CP_UTF8, 0, vi.szCSDVersion, -1, &csd[0], size, nullptr, nullptr);
            str << ": " << csd;
         }
      }
      str << ")";
      return str.str();
   }

   std::string COperatingSystem::getOsArchitecture()
   {
      SYSTEM_INFO si{};
      GetNativeSystemInfo(&si);
      switch (si.wProcessorArchitecture)
      {
      case PROCESSOR_ARCHITECTURE_INTEL:
         return "IA32";
      case PROCESSOR_ARCHITECTURE_MIPS:
         return "MIPS";
      case PROCESSOR_ARCHITECTURE_ALPHA:
         return "ALPHA";
      case PROCESSOR_ARCHITECTURE_PPC:
         return "PPC";
      case PROCESSOR_ARCHITECTURE_IA64:
         return "IA64";
      case PROCESSOR_ARCHITECTURE_IA32_ON_WIN64:
         return "IA64/32";
      case PROCESSOR_ARCHITECTURE_AMD64:
         return "AMD64";
      case PROCESSOR_ARCHITECTURE_ARM:
         return "ARM";
#ifdef PROCESSOR_ARCHITECTURE_ARM64
      case PROCESSOR_ARCHITECTURE_ARM64:
         return "ARM64";
#endif
      default:
         return "Unknown";
      }
   }

   boost::process::process COperatingSystem::launchNativeScript(const std::string& scriptPath,
                                                                const std::vector<std::string>& args)
   {
      std::vector<std::string> nativeArgs;
      nativeArgs.push_back("/c");
      nativeArgs.push_back(scriptPath);
      nativeArgs.insert(nativeArgs.end(), args.begin(), args.end());
      return boost::process::process(boost::asio::system_executor(),
                                    boost::process::environment::find_executable("cmd.exe"),
                                    nativeArgs);
   }
} //namespace tools
