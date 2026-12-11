#pragma once
#include "IBufferLogger.h"

namespace shared::communication
{
   class CBufferLoggerFactory final
   {
   public:
      static boost::shared_ptr<IBufferLogger> makeAsciiBufferLogger(const std::string& logLevel);
      static boost::shared_ptr<IBufferLogger> makeBufferLogger(const std::string& logLevel);
   };
}



