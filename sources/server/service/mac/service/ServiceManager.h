#pragma once

#include "service/ServiceCommon.h"
#include "service/unix/UnixDaemon.h"
#include <CLI/App.hpp>
#include <filesystem>

using SServiceOptions = SUnixDaemonOptions;

//-----------------------------
///\brief macOS daemon manager
//-----------------------------
class CServiceManager final
{
public:
   using NotifyReadyCallback = service::NotifyReadyCallback;
   using RunCallback = service::RunCallback;

   static void defineOptions(CLI::App& app,
                             SServiceOptions& options);

   static std::vector<std::string> normalizeServiceArguments(const std::vector<std::string>& args);

   static std::filesystem::path getExecutablePath(const char* argv0 = nullptr);

   static int run(const SServiceOptions& options,
                  const std::filesystem::path& executablePath,
                  const RunCallback& runCallback);
};
