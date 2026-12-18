#pragma once

#include <memory>
#include <string>
#include <boost/shared_ptr.hpp>
#include "logInternal/ILogStream.h"

namespace spdlog
{
   class logger;
}

namespace shared
{
 
   //--------------------------------------------------------------
   /// \brief	    Log a message (stream way)
   //--------------------------------------------------------------
   #define YADOMS_LOG(lvl) shared::CLog::logStream()->lvl()

   //--------------------------------------------------------------
   /// \brief	    Configure the logger by settings the current thread name
   //--------------------------------------------------------------
   #define YADOMS_LOG_CONFIGURE(threadname) shared::CLog::setThreadName(threadname);
   

   //--------------------------------------------------------------
   /// \brief	    Class which keeps statically the logger
   //--------------------------------------------------------------
   class CLog
   {
   public:
      //--------------------------------------------------------------
      /// \brief	    Get the main logger stream
      /// \return     The main logger stream (shread ptr)
      //--------------------------------------------------------------
      static boost::shared_ptr<logInternal::ILogStream> logStream();
      static void configure(const std::string& logLevel,
                            const std::string& logFilePath,
                            bool consoleOutput);
      static std::shared_ptr<spdlog::logger> logger();

      static void setThreadName(const std::string& name);
      static const std::string& getCurrentThreadName();
   };

} // namespace shared