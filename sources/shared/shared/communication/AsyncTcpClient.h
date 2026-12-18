#pragma once
#include <chrono>
#include <thread>
#include "IAsyncPort.h"
#include "IReceiveBufferHandler.h"

namespace shared::communication
{
   //--------------------------------------------------------------
   /// \brief	This class manage a serial port
   //--------------------------------------------------------------
   class CAsyncTcpClient final : public IAsyncPort
   {
   public:
      //--------------------------------------------------------------
      /// \brief	Constructor
      /// \param[in] serverAddress        Server IP address or DNS name
      /// \param[in] serverPort           Server portNumber
      /// \param[in] connectRetryDelay    Delay between 2 connection retries
      //--------------------------------------------------------------
      CAsyncTcpClient(
         std::string serverAddress,
         std::string serverPort,
         std::chrono::seconds connectRetryDelay = std::chrono::seconds(30));

      CAsyncTcpClient(const CAsyncTcpClient&) = delete;
      CAsyncTcpClient(CAsyncTcpClient&&) = delete;
      CAsyncTcpClient& operator=(CAsyncTcpClient&&) = delete;
      CAsyncTcpClient& operator=(const CAsyncTcpClient&) = delete;

      ~CAsyncTcpClient() override;

      // IAsyncPort Implementation
      void setReceiveBufferMaxSize(std::size_t size) override;
      void start() override;
      void stop() override;
      bool isConnected() const override;
      void subscribeForConnectionEvents(event::CEventHandler& forEventHandler,
                                        int forId) override;
      void setReceiveBufferHandler(boost::shared_ptr<IReceiveBufferHandler> handler) override;
      void send(const CByteBuffer& buffer) override;
      void sendText(const std::string& content) override;
      void flush() override;
      // [END] IAsyncPort Implementation

   protected:
      //--------------------------------------------------------------
      /// \brief	Close the connection
      //--------------------------------------------------------------
      void disconnect();

      //--------------------------------------------------------------
      /// \brief	Try to connect asynchronously
      //--------------------------------------------------------------
      void tryConnect();

      //--------------------------------------------------------------
      /// \brief	                     Handler called after end point was resolved
      /// \param[in] error             Error code (should be 0)
      /// \param[in] results           Resolved end point list
      //--------------------------------------------------------------
      void handleEndPointResolve(const boost::system::error_code& error,
                                 const boost::asio::ip::tcp::resolver::results_type& results);

      //--------------------------------------------------------------
      /// \brief	                     Handler called when after connect
      /// \param[in] error             Error code (should be 0)
      //--------------------------------------------------------------
      void handleTryConnect(const boost::system::error_code& error);


      //--------------------------------------------------------------
      /// \brief	                     Handler called when connect retry timer expires
      /// \param[in] error             Error code (should be 0)
      //--------------------------------------------------------------
      void reconnectTimerHandler(const boost::system::error_code& error);

      //--------------------------------------------------------------
      /// \brief	Wait for something to read on the port
      //--------------------------------------------------------------
      void startRead();

      //--------------------------------------------------------------
      /// \brief	                     End of read operation handler
      /// \param[in] error             Result of operation
      /// \param[in] bytesTransferred  Read bytes number
      //--------------------------------------------------------------
      void readCompleted(const boost::system::error_code& error,
                         std::size_t bytesTransferred);

      //--------------------------------------------------------------
      /// \brief	                     Notify the event handler for connection event : SUCCESS
      //--------------------------------------------------------------
      void notifyEventHandler() const;

      //--------------------------------------------------------------
      /// \brief	                           Notify the event handler for connection event : ERROR
      /// \param[in] i18nErrorMessage        The i18n string representing the error : "serialport.failToOpen" -> "Impossible d'ouvrir le port ethernet"
      //--------------------------------------------------------------
      void notifyEventHandler(const std::string& i18nErrorMessage) const;

      //--------------------------------------------------------------
      /// \brief	                     Send buffer content
      /// \param[in] buffer            The buffer to send
      //--------------------------------------------------------------
      void sendBuffer(const boost::asio::const_buffer& buffer);

   private:
      //--------------------------------------------------------------
      /// \brief	boost:asio context
      //--------------------------------------------------------------
      boost::asio::io_context _io;

      //--------------------------------------------------------------
      /// \brief	The boost socket port
      //--------------------------------------------------------------
      boost::asio::ip::tcp::socket _boostSocket;

      //--------------------------------------------------------------
      /// \brief	The server address resolver
      //--------------------------------------------------------------
      boost::asio::ip::tcp::resolver _serverAdressResolver;

      //--------------------------------------------------------------
      /// \brief	The server address/port
      //--------------------------------------------------------------
      std::string _serverAddress;
      std::string _serverPort;

      //--------------------------------------------------------------
      /// \brief	Read buffer for asynchronous operations
      //--------------------------------------------------------------
      CByteBuffer _asyncReadBuffer = CByteBuffer(512);

      //--------------------------------------------------------------
      /// \brief	The event handler to notify for connection events   
      //--------------------------------------------------------------
      event::CEventHandler* _connectStateEventHandler = nullptr;

      //--------------------------------------------------------------
      /// \brief	The event id to notify for connection events  
      //--------------------------------------------------------------
      int _connectStateEventId;

      //--------------------------------------------------------------
      /// \brief	The receive buffer handler
      //--------------------------------------------------------------
      boost::shared_ptr<IReceiveBufferHandler> _receiveBufferHandler;

      //--------------------------------------------------------------
      /// \brief	Try to reconnect timer delay
      //--------------------------------------------------------------
      const std::chrono::seconds _connectRetryDelay;

      //--------------------------------------------------------------
      /// \brief	Try to reconnect timer delay
      //--------------------------------------------------------------
      boost::asio::steady_timer _connectRetryTimer;

      //--------------------------------------------------------------
      /// \brief	Thread for asynchronous operations
      //--------------------------------------------------------------
      boost::shared_ptr<std::thread> _asyncThread;
   };
}
