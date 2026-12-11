#pragma once
#include "IBufferLogger.h"

namespace shared::communication
{
   //--------------------------------------------------------------
   /// \brief	This class manage a buffer logger
   //--------------------------------------------------------------
   class CNoBufferLogger final : public IBufferLogger
   {
   public:
      explicit CNoBufferLogger() = default;

      virtual ~CNoBufferLogger() = default;

      // IBufferLogger implementation
      void logReceived(const CByteBuffer& data) override;
      void logSent(const CByteBuffer& data) override;
      std::string msgToString(const CByteBuffer& data) const override;
      // [END] IBufferLogger implementation
   };
}


