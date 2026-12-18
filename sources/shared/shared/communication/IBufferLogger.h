#pragma once
#include <string>
#include "ByteBuffer.hpp"

namespace shared::communication
{
   //--------------------------------------------------------------
   /// \brief	This interface manage a raw buffer logger
   //--------------------------------------------------------------
   class IBufferLogger
   {
   public:
      virtual ~IBufferLogger() = default;

      //--------------------------------------------------------------
      /// \brief	            Log buffer as recieved data
      /// \param[in] log      Buffer to log
      //--------------------------------------------------------------
      virtual void logReceived(const CByteBuffer& data) = 0;

      //--------------------------------------------------------------
      /// \brief	            Log buffer as sent data
      /// \param[in] log      Buffer to log
      //--------------------------------------------------------------
      virtual void logSent(const CByteBuffer& data) = 0;

      virtual std::string msgToString(const CByteBuffer& data) const = 0;
   };
}




