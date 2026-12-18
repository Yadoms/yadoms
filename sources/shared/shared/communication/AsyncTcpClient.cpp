#include "stdafx.h"
#include "AsyncTcpClient.h"
#include <shared/Log.h>
#include "PortException.hpp"
#include "Buffer.hpp"
#include "AsyncPortConnectionNotification.h"
#include "shared/i18n/Labels.h"

using namespace shared::communication;


CAsyncTcpClient::CAsyncTcpClient(std::string serverAddress,
                                 std::string serverPort,
                                 std::chrono::seconds connectRetryDelay)
   : _boostSocket(_io),
     _serverAdressResolver(_io),
     _serverAddress(std::move(serverAddress)),
     _serverPort(std::move(serverPort)),
     _connectStateEventId(event::kNoEvent),
     _connectRetryDelay(connectRetryDelay),
     _connectRetryTimer(_io)
{
}

CAsyncTcpClient::~CAsyncTcpClient()
{
   stop();
}

void CAsyncTcpClient::setReceiveBufferMaxSize(std::size_t size)
{
   _asyncReadBuffer.resize(size);
}

void CAsyncTcpClient::start()
{
   if (!!_asyncThread)
      return; // Already started

   // Try to connect
   tryConnect();
   _asyncThread.reset(new std::thread([this] { _io.run(); }));
}

void CAsyncTcpClient::stop()
{
   if (!_asyncThread)
      return; // Already stopped

   disconnect();

   _io.stop();
   _asyncThread->join();
   _asyncThread.reset();
}

void CAsyncTcpClient::disconnect()
{
   if (!_boostSocket.is_open())
      return;

   // Close the port
   try
   {
      _boostSocket.close();
   }
   catch (boost::system::system_error& e)
   {
      YADOMS_LOG(error) << "Failed to close socket " << e.what();
      return;
   }
}

bool CAsyncTcpClient::isConnected() const
{
   return _boostSocket.is_open();
}

void CAsyncTcpClient::subscribeForConnectionEvents(event::CEventHandler& forEventHandler,
                                                   int forId)
{
   _connectStateEventHandler = &forEventHandler;
   _connectStateEventId = forId;
}

void CAsyncTcpClient::setReceiveBufferHandler(boost::shared_ptr<IReceiveBufferHandler> handler)
{
   _receiveBufferHandler = handler;
}

void CAsyncTcpClient::flush()
{
   if (!!_receiveBufferHandler)
      _receiveBufferHandler->flush();
}

void CAsyncTcpClient::reconnectTimerHandler(const boost::system::error_code& error)
{
   if (error.value() != 0)
      throw exception::CException("Error code should be 0 here");

   tryConnect();
}

void CAsyncTcpClient::tryConnect()
{
   if (isConnected())
      YADOMS_LOG(warning) << "Already connected";

   _serverAdressResolver.async_resolve(
      _serverAddress, _serverPort,
      [this](const boost::system::error_code& ec,
             const boost::asio::ip::tcp::resolver::results_type& results)
      {
         handleEndPointResolve(ec, results);
      });
}

void CAsyncTcpClient::handleEndPointResolve(const boost::system::error_code& error,
                                            const boost::asio::ip::tcp::resolver::results_type& results)
{
   if (error)
   {
      // Fail to reconnect, retry after a certain delay
      _connectRetryTimer.expires_after(_connectRetryDelay);
      _connectRetryTimer.async_wait([this](const boost::system::error_code& ec) { reconnectTimerHandler(ec); });
      return;
   }

   // End point is solved, try to connect now
   boost::asio::async_connect(
      _boostSocket,
      results,
      [this](const boost::system::error_code& ec,
             const boost::asio::ip::tcp::endpoint&)
      {
         handleTryConnect(ec);
      });
}

void CAsyncTcpClient::handleTryConnect(const boost::system::error_code& error)
{
   if (error)
   {
      // Fail to reconnect, retry after a certain delay
      _connectRetryTimer.expires_after(_connectRetryDelay);
      _connectRetryTimer.async_wait([this](const boost::system::error_code& ec) { reconnectTimerHandler(ec); });
      return;
   }

   // Connected
   notifyEventHandler();

   // Start listening on the port
   startRead();
}

void CAsyncTcpClient::startRead()
{
   // Start an asynchronous read and call readCompleted when it completes or fails 
   _boostSocket.async_read_some(
      boost::asio::buffer(_asyncReadBuffer.begin(), _asyncReadBuffer.size()),
      [this](const boost::system::error_code& ec,
             std::size_t n)
      {
         readCompleted(ec, n);
      });
}

void CAsyncTcpClient::readCompleted(const boost::system::error_code& error,
                                    std::size_t bytesTransferred)
{
   if (error)
   {
      // boost::asio::error::operation_aborted is fired when stop is required
      if (error == boost::asio::error::operation_aborted)
         return; // Normal stop

      // Error ==> disconnecting
      YADOMS_LOG(error) << "Socket read error : " << error.message();
      disconnect();
      notifyEventHandler(i18n::CLabels::TcpOperationAborted);
      return;
   }

   // Read OK
   CByteBuffer buffer(bytesTransferred);
   memcpy(buffer.begin(), _asyncReadBuffer.begin(), bytesTransferred);

   if (!!_receiveBufferHandler)
      _receiveBufferHandler->push(buffer);

   // Restart read
   startRead();
}

void CAsyncTcpClient::send(const CByteBuffer& buffer)
{
   sendBuffer(boost::asio::const_buffer(buffer.begin(), buffer.size()));
}

void CAsyncTcpClient::sendText(const std::string& content)
{
   sendBuffer(boost::asio::buffer(content));
}

void CAsyncTcpClient::sendBuffer(const boost::asio::const_buffer& buffer)
{
   try
   {
      _boostSocket.write_some(buffer);
   }
   catch (boost::system::system_error& e)
   {
      // boost::asio::error::eof is the normal stop
      if (e.code() != boost::asio::error::eof)
      {
         YADOMS_LOG(error) << "Socket write text error : " << e.what();
         disconnect();
      }

      if (e.code() == boost::asio::error::eof)
         notifyEventHandler(i18n::CLabels::TcpConnectionClosed);
      else
         notifyEventHandler(i18n::CLabels::TcpConnectionError);

      throw CPortException((e.code() == boost::asio::error::eof) ? CPortException::kConnectionClosed : CPortException::kConnectionError, e.what());
   }
}

void CAsyncTcpClient::notifyEventHandler() const
{
   if (_connectStateEventHandler)
   {
      auto param = boost::make_shared<CAsyncPortConnectionNotification>();
      _connectStateEventHandler->postEvent(_connectStateEventId, param);
   }
}

void CAsyncTcpClient::notifyEventHandler(const std::string& i18nErrorMessage) const
{
   if (_connectStateEventHandler)
   {
      auto param = boost::make_shared<CAsyncPortConnectionNotification>(i18nErrorMessage);
      _connectStateEventHandler->postEvent(_connectStateEventId, param);
   }
}
