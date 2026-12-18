#pragma once
#include "service/ServiceManager.h"
#include "startupOptions/StartupOptions.h"
#include "IRunningInformation.h"
#include "IPathProvider.h"
#include "logging/LogConfiguration.h"
#include <filesystem>
#include <optional>
#include <string>

//-----------------------------
///\brief Yadoms application
//-----------------------------
class CYadomsServer final
{
public:
   CYadomsServer();

   CYadomsServer(const CYadomsServer&) = delete;
   CYadomsServer(CYadomsServer&&) = delete;
   CYadomsServer& operator=(const CYadomsServer&) = delete;
   CYadomsServer& operator=(CYadomsServer&&) = delete;

   ~CYadomsServer() = default;

   //-----------------------------
   ///\brief Parse command line options using CLI11
   ///\param [in] argc           Argument count
   ///\param [in] argv           Argument values (UTF-8)
   ///\param [out] serviceOptions Parsed service/daemon options
   ///\return std::nullopt to continue running, or exit code if handled (help, version, error)
   //-----------------------------
   std::optional<int> parseCommandLine(int argc,
                                       const char* const argv[],
                                       SServiceOptions& serviceOptions) const;

   //-----------------------------
   ///\brief Initialize configuration, working directory, logging, and proxy
   ///\param [in] executablePath Full path to the Yadoms executable
   //-----------------------------
   void initialize(const std::filesystem::path& executablePath);

   //-----------------------------
   ///\brief Run the Yadoms server until termination is requested
   ///\param [in] executablePath Full path to the Yadoms executable
   ///\param [in] notifyReady    Optional callback invoked once server is running
   ///\return Process exit code
   //-----------------------------
   int run(const std::filesystem::path& executablePath,
           const CServiceManager::NotifyReadyCallback& notifyReady = {}) const;

   //-----------------------------
   ///\brief Uninitialize application on shutdown
   //-----------------------------
   void uninitialize() const;

protected:
   static std::string versionString();

private:
   //-----------------------------
   ///\brief Setup global proxy settings
   //-----------------------------
   void setupProxy() const;

   boost::shared_ptr<startupOptions::CStartupOptions> _startupOptions;
   boost::shared_ptr<const IPathProvider> _pathProvider;
   boost::shared_ptr<IRunningInformation> _runningInformation;
   boost::shared_ptr<logging::CLogConfiguration> _logConfiguration;
};
