#pragma once
#include <shared/versioning/SemVer.h>
#include <boost/process/process.hpp>

namespace tools
{
   class COperatingSystem
   {
   public:
      //--------------------------------------------------------------
      /// \brief	                  Shutdown the system
      /// \param[in] andRestart     Shutdown and restart if true
      /// \return                   true if success
      //--------------------------------------------------------------
      static bool shutdown(bool andRestart = false);

      //--------------------------------------------------------------
      /// \brief	                  Get the system name
      /// \return                   System name
      //--------------------------------------------------------------
      static std::string getName();

      //--------------------------------------------------------------
      /// \brief	                  Get the system version (converted to CSemVer)
      /// \return                   System version
      /// \throw shared::exception::CException if error getting OS version
      //--------------------------------------------------------------
      static shared::versioning::CSemVer getVersion();

      //--------------------------------------------------------------
      /// \brief	                  Get the operating system name (e.g. "Windows NT", "Linux", "Darwin")
      /// \return                   Operating system name
      //--------------------------------------------------------------
      static std::string getOsName();

      //--------------------------------------------------------------
      /// \brief	                  Get the operating system display name (e.g. "Windows 11", "Linux", "Darwin")
      /// \return                   Operating system display name
      //--------------------------------------------------------------
      static std::string getOsDisplayName();

      //--------------------------------------------------------------
      /// \brief	                  Get the operating system version (e.g. "10.0 (Build 26200)")
      /// \return                   Operating system version
      //--------------------------------------------------------------
      static std::string getOsVersion();

      //--------------------------------------------------------------
      /// \brief	                  Get the operating system architecture (e.g. "AMD64", "x86_64")
      /// \return                   Operating system architecture
      //--------------------------------------------------------------
      static std::string getOsArchitecture();

      //--------------------------------------------------------------
      /// \brief	                  Launch native script (batch for Windows, bash for Linux)
      /// \param[in] scriptPath     The script path (dir + filename + extension)
      /// \param[in] args           The script args
      /// \return                   The started process handle
      //--------------------------------------------------------------
      static boost::process::process launchNativeScript(const std::string& scriptPath,
                                                       const std::vector<std::string>& args);
   };
} //namespace tools
