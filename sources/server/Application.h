#pragma once
#include <Poco/Util/ServerApplication.h>
#include "startupOptions/StartupOptions.h"
#include "IRunningInformation.h"
#include "IPathProvider.h"
#include "logging/LogConfiguration.h"


//-----------------------------
///\brief Yadoms application
//-----------------------------
class CYadomsServer final : public Poco::Util::ServerApplication
{
public:
   CYadomsServer();

   CYadomsServer(const CYadomsServer&) = delete;
   CYadomsServer(CYadomsServer&&) = delete;
   CYadomsServer& operator=(const CYadomsServer&) = delete;
   CYadomsServer& operator=(CYadomsServer&&) = delete;

   ~CYadomsServer() override = default;

   //-----------------------------
   ///\brief Parse command line options using CLI11
   ///\param [in] argc Argument count
   ///\param [in] argv Argument values
   ///\return std::nullopt to continue running, or exit code if handled (help, version, error)
   //-----------------------------
   std::optional<int> parseCommandLine(int argc,
                                       const char* const argv[]) const;
#ifdef _WIN32
   std::optional<int> parseCommandLine(int argc,
                                       const wchar_t* const argv[]) const;
#endif

protected:
   // Poco::Util::ServerApplication implementation
   void initialize(Application& self) override;
   void uninitialize() override;
   int main(const ArgVec&) override;
   // [END] Poco::Util::ServerApplication implementation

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
