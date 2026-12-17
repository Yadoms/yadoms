#pragma once

#include "service/ServiceCommon.h"
#include <CLI/App.hpp>
#include <filesystem>
#include <optional>

//-----------------------------
///\brief Unix daemon command-line options
//-----------------------------
struct SUnixDaemonOptions
{
   bool daemon = false;
   std::optional<std::filesystem::path> pidFile;
   std::optional<unsigned int> umask;
};

namespace service
{
   void defineUnixDaemonOptions(CLI::App& app,
                                SUnixDaemonOptions& options);

   int runUnixDaemon(const SUnixDaemonOptions& options,
                     const RunCallback& runCallback);
} // namespace service
