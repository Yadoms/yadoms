#pragma once
#include "shared/DataContainer.h"

namespace shared::i18n
{
   //-----------------------------------------------------------------------------
   /// \brief Class which contains standard i18n labels that a client can use
   //----------------------------------------------------------------------------
   class CLabels final
   {
   public:
      static const std::string SerialPortFailToOpen;

      static const std::string SerialPortConnectionClosed;
      static const std::string SerialPortConnectionError;
      static const std::string SerialPortFailToCommunicateWithHardware;
      static const std::string SerialPortError;
      static const std::string TcpConnectionClosed;
      static const std::string TcpConnectionError;
      static const std::string TcpOperationAborted;
   };
}
