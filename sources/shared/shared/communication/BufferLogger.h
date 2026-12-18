#pragma once
#include "IBufferLogger.h"
#include <spdlog/common.h>

namespace shared::communication
{
   //--------------------------------------------------------------
   /// \brief	This class manage a buffer logger
   //--------------------------------------------------------------
   class CBufferLogger : public IBufferLogger
   {
   public:
      //--------------------------------------------------------------
      /// \brief	            Constructor
      /// \param[in] logLevel Log level to use (string from known log levels)
      //--------------------------------------------------------------
      explicit CBufferLogger(const std::string& logLevel = "information");

      virtual ~CBufferLogger();

      // IBufferLogger implementation
      void logReceived(const CByteBuffer& data) override;
      void logSent(const CByteBuffer& data) override;
      std::string msgToString(const CByteBuffer& data) const override;
      // [END] IBufferLogger implementation

   protected:
      const spdlog::level::level_enum _logLevel;
   };
}



