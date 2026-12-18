#pragma once
#include <shared/event/EventHandler.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <thread>

//--------------------------------------------------------------
/// \brief Configuration of the plugin HTTP server
//--------------------------------------------------------------
class CSigfoxHTTPServer
{
public:
   CSigfoxHTTPServer(shared::event::CEventHandler& receiveDataEventHandler,
                     int receiveDataEventId,
                     unsigned short port);
   ~CSigfoxHTTPServer();

   void start();
   void stop();

private:
   void acceptNextConnection();

   shared::event::CEventHandler& m_receiveDataEventHandler;
   int m_receiveDataEventId;
   boost::asio::io_context m_ioContext;
   boost::asio::ip::tcp::acceptor m_acceptor;
   std::thread m_serverThread;
};