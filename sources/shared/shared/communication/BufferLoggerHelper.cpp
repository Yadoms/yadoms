#include "stdafx.h"
#include "BufferLoggerHelper.h"
#include <shared/Log.h>

namespace shared
{
   namespace communication
   {
      void CBufferLoggerHelper::log(const spdlog::level::level_enum logLevel,
                                    const std::string& str)
      {
         switch (logLevel)
         {
         case spdlog::level::critical:
            YADOMS_LOG(critical) << str;
            break;
         case spdlog::level::err:
            YADOMS_LOG(error) << str;
            break;
         case spdlog::level::warn:
            YADOMS_LOG(warning) << str;
            break;
         case spdlog::level::info:
            YADOMS_LOG(information) << str;
            break;
         case spdlog::level::debug:
            YADOMS_LOG(debug) << str;
            break;
         case spdlog::level::trace:
            YADOMS_LOG(trace) << str;
            break;
         default:
            YADOMS_LOG(information) << str;
            break;
         }
      }

      spdlog::level::level_enum CBufferLoggerHelper::fromLoglevelString(const std::string& stringLogLevel)
      {
         if (stringLogLevel == "fatal" || stringLogLevel == "critical")
            return spdlog::level::critical;
         if (stringLogLevel == "error")
            return spdlog::level::err;
         if (stringLogLevel == "warning")
            return spdlog::level::warn;
         if (stringLogLevel == "notice" || stringLogLevel == "information")
            return spdlog::level::info;
         if (stringLogLevel == "debug")
            return spdlog::level::debug;
         if (stringLogLevel == "trace")
            return spdlog::level::trace;

         YADOMS_LOG(warning) << "CAsciiBufferLeveledLogger : unsupported log level " << stringLogLevel << ", will use information level";
         return spdlog::level::info;
      }
   }
} // namespace shared::communication


