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
   ~CYadomsServer() override = default;

   //-----------------------------
   ///\brief Parse command line options using CLI11
   ///\param [in] argc Argument count
   ///\param [in] argv Argument values
   ///\return std::nullopt to continue running, or exit code if handled (help, version, error)
   //-----------------------------
   std::optional<int> parseCommandLine(int argc, const char* const argv[]) const;
#if defined(_WIN32)
   std::optional<int> parseCommandLine(int argc, const wchar_t* const argv[]) const;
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

   //-----------------------------
   ///\brief Startup options
   //-----------------------------
   boost::shared_ptr<startupOptions::CStartupOptions> m_startupOptions;

   //-----------------------------
   ///\brief Path provider
   //-----------------------------
   boost::shared_ptr<const IPathProvider> m_pathProvider;

   //-----------------------------
   ///\brief Running information
   //-----------------------------
   boost::shared_ptr<IRunningInformation> m_runningInformation;

   //-----------------------------
   ///\brief Log configuration
   //-----------------------------
   boost::shared_ptr<logging::CLogConfiguration> m_logConfiguration;
};
