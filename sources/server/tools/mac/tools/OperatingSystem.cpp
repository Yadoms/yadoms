#include "stdafx.h"
#include "OperatingSystem.h"
#include <sys/utsname.h>
#include <boost/asio/system_executor.hpp>
#include <boost/process/environment.hpp>
#include <shared/Log.h>
#include <shared/exception/Exception.hpp>
#include <CoreServices/CoreServices.h>
#include <Carbon/Carbon.h>

namespace tools {

   OSStatus SendAppleEventToSystemProcess(AEEventID EventToSend)
   {
      AEAddressDesc targetDesc;
      static const ProcessSerialNumber kPSNOfSystemProcess = { 0, kSystemProcess };
      AppleEvent eventReply = {typeNull, NULL};
      AppleEvent appleEventToSend = {typeNull, NULL};

      OSStatus error ;

      error = AECreateDesc(typeProcessSerialNumber, &kPSNOfSystemProcess, 
         sizeof(kPSNOfSystemProcess), &targetDesc);

      if (error != noErr)
         return(error);

      error = AECreateAppleEvent(kCoreEventClass, EventToSend, &targetDesc, 
         kAutoGenerateReturnID, kAnyTransactionID, &appleEventToSend);

      AEDisposeDesc(&targetDesc);
      if (error != noErr)
         return(error);

      error = AESend(&appleEventToSend, &eventReply, kAENoReply, 
         kAENormalPriority, kAEDefaultTimeout, NULL, NULL);

      AEDisposeDesc(&appleEventToSend);
      if (error != noErr)
         return(error);

      AEDisposeDesc(&eventReply);

      return(error); 
   }

   bool COperatingSystem::shutdown(bool andRestart)
   {
      OSStatus error;
      if (andRestart)
         error = SendAppleEventToSystemProcess(kAERestart);
      else
         error = SendAppleEventToSystemProcess(kAEShutDown);

      if (error == noErr)
      {
         if (andRestart)
            YADOMS_LOG(information) << "System will restart...";
         else
            YADOMS_LOG(information) << "System will shutdown...";

         return true;
      }
      else
      {
         if (andRestart)
            YADOMS_LOG(information) << "System fails to restart...";
         else
            YADOMS_LOG(information) << "System fails to shutdown...";

         return false;
      }
   }

   std::string COperatingSystem::getName()
   {
      return "mac";
   }
   
   shared::versioning::CSemVer COperatingSystem::getVersion()
   {
      // getOsVersion() already returns version like "10.4.0"
      shared::versioning::CSemVer version(getOsVersion());
      return version;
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
      std::vector<std::string> nativeArgs = args;
      nativeArgs.insert(nativeArgs.begin(), scriptPath);
      YADOMS_LOG(debug) << "launchNativeScript sh with args " << boost::algorithm::join(nativeArgs, ", ");
      return boost::process::process(boost::asio::system_executor(),
                                    boost::process::environment::find_executable("sh"),
                                    nativeArgs);
   }
   
} //namespace tools
