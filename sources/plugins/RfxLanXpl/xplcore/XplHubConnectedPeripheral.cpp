#include "stdafx.h"
#include "XplHubConnectedPeripheral.h"
#include "XplMessage.h"
#include <shared/currentTime/Provider.h>
#include <shared/Log.h>

namespace xplcore
{
   CXplHubConnectedPeripheral::CXplHubConnectedPeripheral(boost::asio::io_context& ioContext,
                                                          const boost::asio::ip::udp::endpoint& sender,
                                                          unsigned short portNumber,
                                                          int interval,
                                                          const std::string& debugName)
      : m_portNumber(portNumber),
        m_interval(interval),
        m_lastTimeSeen(shared::currentTime::Provider().now()),
        m_socket(ioContext, boost::asio::ip::udp::v4())
   {
      m_socket.set_option(boost::asio::socket_base::reuse_address(true));
      m_socket.set_option(boost::asio::socket_base::broadcast(true));
      m_socket.connect(boost::asio::ip::udp::endpoint(sender.address(), portNumber));
      YADOMS_LOG(information) << "Peripheral " << debugName << " found @" << sender.address().to_string() ;
   }

   CXplHubConnectedPeripheral::~CXplHubConnectedPeripheral()
   {
      boost::system::error_code ec;
      m_socket.close(ec);
   }

   int CXplHubConnectedPeripheral::getPortNumber() const
   {
      return m_portNumber;
   }

   int CXplHubConnectedPeripheral::getInterval() const
   {
      return m_interval;
   }

   void CXplHubConnectedPeripheral::setInterval(int interval)
   {
      m_interval = interval;
   }

   boost::posix_time::ptime CXplHubConnectedPeripheral::getLastTimeSeen() const
   {
      return m_lastTimeSeen;
   }

   void CXplHubConnectedPeripheral::updateLastTimeSeenFromNow()
   {
      m_lastTimeSeen = shared::currentTime::Provider().now();
   }

   void CXplHubConnectedPeripheral::updateLastTimeSeen(boost::posix_time::ptime time)
   {
      m_lastTimeSeen = time;
   }

   void CXplHubConnectedPeripheral::sendMessage(const CXplMessage& message)
   {
      const auto buf = message.toString();
      m_socket.send(boost::asio::buffer(buf));
   }
} // namespace xplcore


