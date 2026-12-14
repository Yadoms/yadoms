#pragma once
#include "IBufferLogger.h"
#include <spdlog/common.h>

namespace shared::communication
{
   //--------------------------------------------------------------
   /// \brief	This class manage an ASCII buffer logger
   //--------------------------------------------------------------
   class CAsciiBufferLogger final : public IBufferLogger
   {
   public:
      //--------------------------------------------------------------
      /// \brief	            Constructor
      /// \param[in] logLevel Log level to use (string from known log levels)
      //--------------------------------------------------------------
      explicit CAsciiBufferLogger(const std::string& logLevel = "information");

      CAsciiBufferLogger(const CAsciiBufferLogger&) = delete;
      CAsciiBufferLogger(CAsciiBufferLogger&&) = delete;
      CAsciiBufferLogger& operator=(const CAsciiBufferLogger&) = delete;
      CAsciiBufferLogger& operator=(CAsciiBufferLogger&&) = delete;

      ~CAsciiBufferLogger() override = default;

      // IBufferLogger implementation
      void logReceived(const CByteBuffer& data) override;
      void logSent(const CByteBuffer& data) override;
      std::string msgToString(const CByteBuffer& data) const override;
      // [END] IBufferLogger implementation

   protected:
      const spdlog::level::level_enum _logLevel;
   };
}

