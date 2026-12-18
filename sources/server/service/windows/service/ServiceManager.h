#pragma once

#include "service/ServiceCommon.h"
#include <CLI/App.hpp>
#include <filesystem>
#include <string>

//-----------------------------
///\brief Windows Service command-line options
//-----------------------------
struct SServiceOptions
{
   bool registerService = false;
   bool unregisterService = false;
   std::string displayName;
   std::string description;
   std::string startup = "manual";
};

//-----------------------------
///\brief Windows Service Control Manager (SCM) manager
//-----------------------------
class CServiceManager final
{
public:
   using NotifyReadyCallback = service::NotifyReadyCallback;
   using RunCallback = service::RunCallback;

   //-----------------------------
   ///\brief Define Windows service CLI options on a CLI11 app
   ///\param [in,out] app     CLI11 application
   ///\param [out]    options Parsed options target
   //-----------------------------
   static void defineOptions(CLI::App& app,
                             SServiceOptions& options);

   //-----------------------------
   ///\brief Normalize legacy "--option:value" syntax to "--option=value" for service options
   ///\param [in] args Input UTF-8 arguments
   ///\return Normalized arguments
   //-----------------------------
   static std::vector<std::string> normalizeServiceArguments(const std::vector<std::string>& args);

   //-----------------------------
   ///\brief Resolve the full path to the current executable
   ///\param [in] argv0 Unused on Windows
   ///\return Full path to the executable
   //-----------------------------
   static std::filesystem::path getExecutablePath(const char* argv0 = nullptr);

   //-----------------------------
   ///\brief Execute service registration/unregistration or run via SCM / console fallback
   ///\param [in] options        Service options
   ///\param [in] executablePath Full path to the executable
   ///\param [in] runCallback    Application main loop callback
   ///\return Process exit code
   //-----------------------------
   static int run(const SServiceOptions& options,
                  const std::filesystem::path& executablePath,
                  const RunCallback& runCallback);
};
