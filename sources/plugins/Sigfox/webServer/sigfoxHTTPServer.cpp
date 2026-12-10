#include "stdafx.h"
#include "sigfoxHTTPServer.h"

#include <boost/algorithm/string/predicate.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <shared/DataContainer.h>
#include <shared/Log.h>

#include <chrono>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

namespace
{
   namespace beast = boost::beast;
   namespace http = beast::http;
   using tcp = boost::asio::ip::tcp;

   class CSigfoxHttpSession : public std::enable_shared_from_this<CSigfoxHttpSession>
   {
   public:
      CSigfoxHttpSession(tcp::socket socket,
                         shared::event::CEventHandler& receiveDataEventHandler,
                         int receiveDataEventId)
         : m_stream(std::move(socket)),
           m_receiveDataEventHandler(receiveDataEventHandler),
           m_receiveDataEventId(receiveDataEventId)
      {
         m_parser.body_limit(1024 * 1024);
      }

      void start()
      {
         m_stream.expires_after(std::chrono::seconds(30));
         http::async_read(m_stream,
                          m_buffer,
                          m_parser,
                          [self = shared_from_this()](const boost::system::error_code& error, std::size_t)
                          {
                             self->onRead(error);
                          });
      }

   private:
      void onRead(const boost::system::error_code& error)
      {
         if (error)
         {
            if (error == http::error::body_limit)
               return sendResponse(http::status::payload_too_large);
            if (error != http::error::end_of_stream)
               YADOMS_LOG(debug) << "Failed to read Sigfox HTTP request: " << error.message();
            return close();
         }

         auto responseStatus = http::status::ok;
         try
         {
            processRequest(m_parser.get());
         }
         catch (const std::exception& exception)
         {
            YADOMS_LOG(error) << "Failed to process Sigfox HTTP request: " << exception.what();
            responseStatus = http::status::internal_server_error;
         }
         sendResponse(responseStatus);
      }

      void processRequest(const http::request<http::string_body>& request)
      {
         const std::string_view target(request.target().data(), request.target().size());
         const auto firstTokenStart = target.find_first_not_of('/');
         const auto firstTokenEnd = firstTokenStart == std::string_view::npos
                                       ? std::string_view::npos
                                       : target.find('/', firstTokenStart);
         const auto firstToken = firstTokenStart == std::string_view::npos
                                    ? std::string_view()
                                    : target.substr(firstTokenStart, firstTokenEnd - firstTokenStart);

         if (request.method() == http::verb::post && firstToken == "sigfox")
         {
            const auto contentTypeHeader = request.find(http::field::content_type);
            const auto contentType = contentTypeHeader == request.end()
                                        ? std::string()
                                        : std::string(contentTypeHeader->value().data(), contentTypeHeader->value().size());
            if (boost::icontains(contentType, "application/json"))
            {
               m_receiveDataEventHandler.postEvent<boost::shared_ptr<shared::CDataContainer>>(
                  m_receiveDataEventId,
                  shared::CDataContainer::make(request.body()));
            }
            else
            {
               YADOMS_LOG(information) << "The content type is " << contentType << " and it could not be parsed";
            }
         }
         else
         {
            if (request.method() != http::verb::post)
               YADOMS_LOG(information) << "Method " << request.method_string() << " is not treated";
            if (firstToken != "sigfox")
            {
               YADOMS_LOG(information) << "URI " << target << " is not correct";
               YADOMS_LOG(information) << "URI should be /sigfox";
            }
         }
      }

      void sendResponse(http::status status)
      {
         m_response.version(11);
         m_response.result(status);
         m_response.set(http::field::content_type, "text/html");
         m_response.keep_alive(false);
         m_stream.expires_after(std::chrono::seconds(30));
         http::async_write(m_stream,
                           m_response,
                           [self = shared_from_this()](const boost::system::error_code&, std::size_t)
                           {
                              self->close();
                           });
      }

      void close()
      {
         boost::system::error_code ignored;
         m_stream.socket().shutdown(tcp::socket::shutdown_both, ignored);
         m_stream.socket().close(ignored);
      }

      beast::tcp_stream m_stream;
      beast::flat_buffer m_buffer;
      http::request_parser<http::string_body> m_parser;
      http::response<http::empty_body> m_response;
      shared::event::CEventHandler& m_receiveDataEventHandler;
      int m_receiveDataEventId;
   };
}

CSigfoxHTTPServer::CSigfoxHTTPServer(shared::event::CEventHandler& receiveDataEventHandler,
                                     int receiveDataEventId,
                                     unsigned short port)
   : m_receiveDataEventHandler(receiveDataEventHandler),
     m_receiveDataEventId(receiveDataEventId),
     m_acceptor(m_ioContext)
{
   const tcp::endpoint endpoint(tcp::v4(), port);
   m_acceptor.open(endpoint.protocol());
   m_acceptor.set_option(boost::asio::socket_base::reuse_address(true));
   m_acceptor.bind(endpoint);
   m_acceptor.listen();
}

CSigfoxHTTPServer::~CSigfoxHTTPServer()
{
   stop();
}

void CSigfoxHTTPServer::start()
{
   if (m_serverThread.joinable())
      return;

   acceptNextConnection();
   YADOMS_LOG(trace) << "web server started at port " << m_acceptor.local_endpoint().port();
   m_serverThread = std::thread([this]
   {
      m_ioContext.run();
   });
}

void CSigfoxHTTPServer::stop()
{
   if (!m_serverThread.joinable())
      return;

   m_ioContext.stop();
   m_serverThread.join();

   boost::system::error_code error;
   m_acceptor.close(error);
   if (error)
      YADOMS_LOG(error) << "Failed to close Sigfox HTTP server: " << error.message();

   YADOMS_LOG(trace) << "web server stopped";
}

void CSigfoxHTTPServer::acceptNextConnection()
{
   m_acceptor.async_accept([this](const boost::system::error_code& error, tcp::socket socket)
   {
      if (!error)
      {
         std::make_shared<CSigfoxHttpSession>(std::move(socket),
                                              m_receiveDataEventHandler,
                                              m_receiveDataEventId)->start();
      }
      else if (error != boost::asio::error::operation_aborted)
      {
         YADOMS_LOG(error) << "Failed to accept Sigfox HTTP connection: " << error.message();
      }

      if (m_acceptor.is_open())
         acceptNextConnection();
   });
}