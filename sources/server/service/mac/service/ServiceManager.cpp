#include "stdafx.h"
#include "ServiceManager.h"
#include <mach-o/dyld.h>

void CServiceManager::defineOptions(CLI::App& app,
                                    SServiceOptions& options)
{
   service::defineUnixDaemonOptions(app, options);
}

std::vector<std::string> CServiceManager::normalizeServiceArguments(const std::vector<std::string>& args)
{
   return service::normalizeServiceArguments(args);
}

std::filesystem::path CServiceManager::getExecutablePath(const char* argv0)
{
   uint32_t size = 0;
   _NSGetExecutablePath(nullptr, &size);
   std::string buffer(size, '\0');
   if (_NSGetExecutablePath(buffer.data(), &size) == 0)
   {
      std::error_code ec;
      const auto resolved = std::filesystem::weakly_canonical(std::filesystem::path(buffer.c_str()), ec);
      return ec ? std::filesystem::path(buffer.c_str()) : resolved;
   }

   if (argv0 != nullptr)
   {
      std::error_code ec;
      const auto resolved = std::filesystem::weakly_canonical(std::filesystem::path(argv0), ec);
      return ec ? std::filesystem::path(argv0) : resolved;
   }
   return std::filesystem::current_path();
}

int CServiceManager::run(const SServiceOptions& options,
                         const std::filesystem::path& /*executablePath*/,
                         const RunCallback& runCallback)
{
   return service::runUnixDaemon(options, runCallback);
}
