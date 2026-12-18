#include "stdafx.h"
#include "ServiceManager.h"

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
   std::error_code ec;
   const auto procExe = std::filesystem::read_symlink("/proc/self/exe", ec);
   if (!ec)
      return procExe;

   if (argv0 != nullptr)
   {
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
