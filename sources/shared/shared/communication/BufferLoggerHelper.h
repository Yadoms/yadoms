#pragma once
#include <spdlog/common.h>

namespace shared
{
   namespace communication
   {
      //--------------------------------------------------------------
      /// \brief	This class is a helper for buffer logger
      //--------------------------------------------------------------
      class CBufferLoggerHelper
      {
      public:

         static void log(spdlog::level::level_enum logLevel,
                         const std::string& str);

         static spdlog::level::level_enum fromLoglevelString(const std::string& stringLogLevel);
      };
   }
} // namespace shared::communication


