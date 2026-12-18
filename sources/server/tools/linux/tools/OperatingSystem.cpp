#include "stdafx.h"
#include "OperatingSystem.h"
#include <sys/utsname.h>
#include <boost/algorithm/string.hpp>
#include <boost/asio/system_executor.hpp>
#include <boost/process/environment.hpp>
#include <shared/exception/Exception.hpp>
#include <shared/StringExtension.h>
#include <shared/Log.h>

namespace tools
{
   bool COperatingSystem::shutdown(bool andRestart)
   {
      sync();
      auto rc = system(andRestart ? "shutdown --reboot now" : "shutdown --poweroff now");
      if (rc == -1 || WEXITSTATUS(rc) != 0)
      {
         YADOMS_LOG(warning) << "Error when try to shutdown/reboot : " << strerror(rc) << ", try with sudo...";

         rc = system(andRestart ? "sudo shutdown --reboot now" : "sudo shutdown --poweroff now");
         if (rc == -1 || WEXITSTATUS(rc) != 0)
         {
            YADOMS_LOG(error) << "Error when try to shutdown/reboot (with sudo) : " << strerror(rc);
            return false;
         }

         return true;
      }
      return true;
   }

   std::string COperatingSystem::getName()
   {
      return "linux";
   }
   
   shared::versioning::CSemVer COperatingSystem::getVersion()
   {
      // getOsVersion() returns version like "3.18.7-v7+"
      std::vector<std::string> tokens;
      const auto osVersion = getOsVersion();
      boost::split(tokens, osVersion, boost::is_any_of(".-+"));
      if (tokens.size() < 3)
         throw shared::exception::CException("Unable to get OS version");

      try
      {
         int major = boost::lexical_cast<int>(tokens[0]);
         int minor = boost::lexical_cast<int>(tokens[1]);
         int buildNumber = boost::lexical_cast<int>(tokens[2]);
         shared::versioning::CSemVer version(major, minor, buildNumber);
         return version;         
      }
      catch(...)
      {
         throw shared::exception::CException("Unable to parse OS version");
      }
      

   }

   std::string COperatingSystem::getOsName()
   {
      struct utsname uts{};
      if (uname(&uts) != 0)
         throw shared::exception::CException("Cannot get OS name");
      return uts.sysname;
   }

   std::string COperatingSystem::getOsDisplayName()
   {
      return getOsName();
   }

   std::string COperatingSystem::getOsVersion()
   {
      struct utsname uts{};
      if (uname(&uts) != 0)
         throw shared::exception::CException("Cannot get OS version");
      return uts.release;
   }

   std::string COperatingSystem::getOsArchitecture()
   {
      struct utsname uts{};
      if (uname(&uts) != 0)
         throw shared::exception::CException("Cannot get OS architecture");
      return uts.machine;
   }

   boost::process::process COperatingSystem::launchNativeScript(const std::string& scriptPath,
                                                                const std::vector<std::string>& args)
   {
      YADOMS_LOG(debug) << "launchNativeScript : convert script EOL if needed...";

      // Script can have Windows EOL, so adapt to Unix EOL
      std::ifstream infile(scriptPath);
      std::stringstream buffer;
      buffer << infile.rdbuf();
      auto content = shared::CStringExtension::replaceAllSubstrings(buffer.str(), "\r\n", "\n");
      const auto normalizedScriptPath(std::filesystem::path(scriptPath).parent_path() / (std::string("normalized_") + std::filesystem::path(scriptPath).filename().string()));
      std::ofstream outfile(normalizedScriptPath.string(), std::ios::out | std::ios::trunc);
      outfile << content;
      outfile.close();

      // Make a full copy of args list to insert script path
      std::vector<std::string> nativeArgs;
      nativeArgs.push_back(normalizedScriptPath.string());
      nativeArgs.insert(nativeArgs.end(), args.begin(), args.end());

      YADOMS_LOG(information) << "launchNativeScript : start update script :";
      YADOMS_LOG(information) << "   sh " << boost::algorithm::join(nativeArgs, " ");
      return boost::process::process(boost::asio::system_executor(),
                                    boost::process::environment::find_executable("sh"),
                                    nativeArgs);
   }
   
} //namespace tools
