#pragma once

namespace shared::i18n
{
   //-----------------------------------------------------------------------------
   /// \brief Class which contains standard i18n labels that a client can use
   //----------------------------------------------------------------------------
   class CLabels final
   {
   public:
      static inline const std::string SerialPortFailToOpen = "shared:asyncPort.serial.failToOpen";
      static inline const std::string SerialPortConnectionClosed = "shared:asyncPort.serial.connectionClosed";
      static inline const std::string SerialPortConnectionError = "shared:asyncPort.serial.connectionError";
      static inline const std::string SerialPortFailToCommunicateWithHardware = "shared:asyncPort.serial.failToCommunicateWithHardware";
      static inline const std::string SerialPortError = "shared:asyncPort.serial.error";
      static inline const std::string TcpConnectionClosed = "shared:asyncPort.tcp.connectionClosed";
      static inline const std::string TcpConnectionError = "shared:asyncPort.tcp.connectionError";
      static inline const std::string TcpOperationAborted = "shared:asyncPort.tcp.operationAborted";
   };
}
