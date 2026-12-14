#include "stdafx.h"
#include "WebServer.h"

#include <utility>
#include <oatpp/Environment.hpp>
#include <oatpp/network/Server.hpp>
#include <oatpp/network/tcp/Connection.hpp>
#include <oatpp/network/tcp/server/ConnectionProvider.hpp>
#include <oatpp/web/server/interceptor/AllowCorsGlobal.hpp>
#include <oatpp/web/server/HttpConnectionHandler.hpp>
#include <oatpp/web/server/HttpRouter.hpp>
#include <oatpp-websocket/Handshaker.hpp>
#include <oatpp-openssl/server/ConnectionProvider.hpp>
#include <oatpp-openssl/Config.hpp>
#include "ErrorHandler.h"
#include "RestRequestHandler.h"
#include "WebsocketRequestHandler.h"
#include <shared/Log.h>
#if defined(WIN32) || defined(_WIN32)
#include <winsock2.h>
#endif

using namespace web::oatpp_server;

namespace
{
#if defined(WIN32) || defined(_WIN32)
   // On Windows, shutdown(SD_BOTH) (and even closesocket alone) does not reliably unblock a thread
   // blocked in synchronous recv() on an idle HTTP keep-alive socket, causing HttpConnectionHandler::stop()
   // to wait until the client closes the connection (often 2 minutes).
   // Canceling pending I/O with CancelIoEx and closing the socket handle immediately aborts recv().
   class CWindowsClosingStream final : public oatpp::data::stream::IOStream
   {
   public:
      explicit CWindowsClosingStream(std::shared_ptr<oatpp::data::stream::IOStream> inner)
         : _inner(std::move(inner))
      {
      }

      void close()
      {
         _closed.store(true);
         if (const auto tcpConnection = std::dynamic_pointer_cast<oatpp::network::tcp::Connection>(_inner))
         {
            const auto handle = tcpConnection->getHandle();
            ::CancelIoEx(reinterpret_cast<HANDLE>(handle), nullptr);
            tcpConnection->close();
         }
      }

      const std::shared_ptr<oatpp::data::stream::IOStream>& inner() const { return _inner; }

      oatpp::v_io_size read(void* buffer, v_buff_size count, oatpp::async::Action& action) override
      {
         if (_closed.load())
            return oatpp::IOError::BROKEN_PIPE;
         const auto res = _inner->read(buffer, count, action);
         if (_closed.load())
            return oatpp::IOError::BROKEN_PIPE;
         return res;
      }

      oatpp::v_io_size write(const void* data, v_buff_size count, oatpp::async::Action& action) override
      {
         if (_closed.load())
            return oatpp::IOError::BROKEN_PIPE;
         return _inner->write(data, count, action);
      }

      void setInputStreamIOMode(oatpp::data::stream::IOMode ioMode) override { _inner->setInputStreamIOMode(ioMode); }
      oatpp::data::stream::IOMode getInputStreamIOMode() override { return _inner->getInputStreamIOMode(); }
      oatpp::data::stream::Context& getInputStreamContext() override { return _inner->getInputStreamContext(); }

      void setOutputStreamIOMode(oatpp::data::stream::IOMode ioMode) override { _inner->setOutputStreamIOMode(ioMode); }
      oatpp::data::stream::IOMode getOutputStreamIOMode() override { return _inner->getOutputStreamIOMode(); }
      oatpp::data::stream::Context& getOutputStreamContext() override { return _inner->getOutputStreamContext(); }

   private:
      std::shared_ptr<oatpp::data::stream::IOStream> _inner;
      std::atomic_bool _closed{false};
   };

   class CWindowsClosingInvalidator final : public oatpp::provider::Invalidator<oatpp::data::stream::IOStream>
   {
   public:
      explicit CWindowsClosingInvalidator(
         std::shared_ptr<oatpp::provider::Invalidator<oatpp::data::stream::IOStream>> inner)
         : _inner(std::move(inner))
      {
      }

      void invalidate(const std::shared_ptr<oatpp::data::stream::IOStream>& connection) override
      {
         if (const auto wrapper = std::dynamic_pointer_cast<CWindowsClosingStream>(connection))
         {
            if (_inner)
               _inner->invalidate(wrapper->inner());
            wrapper->close();
            return;
         }

         if (_inner)
            _inner->invalidate(connection);

         if (const auto tcpConnection = std::dynamic_pointer_cast<oatpp::network::tcp::Connection>(connection))
         {
            const auto handle = tcpConnection->getHandle();
            ::CancelIoEx(reinterpret_cast<HANDLE>(handle), nullptr);
            tcpConnection->close();
         }
      }

   private:
      std::shared_ptr<oatpp::provider::Invalidator<oatpp::data::stream::IOStream>> _inner;
   };

   class CWindowsClosingConnectionProvider final : public oatpp::network::ServerConnectionProvider
   {
   public:
      explicit CWindowsClosingConnectionProvider(
         std::shared_ptr<oatpp::network::ServerConnectionProvider> inner)
         : _inner(std::move(inner))
      {
         m_properties = _inner->getProperties();
      }

      oatpp::provider::ResourceHandle<oatpp::data::stream::IOStream> get() override
      {
         auto handle = _inner->get();
         if (!handle)
            return handle;

         if (!_invalidator || _innerInvalidator != handle.invalidator)
         {
            _innerInvalidator = handle.invalidator;
            _invalidator = std::make_shared<CWindowsClosingInvalidator>(_innerInvalidator);
         }

         return oatpp::provider::ResourceHandle<oatpp::data::stream::IOStream>(
            std::make_shared<CWindowsClosingStream>(handle.object),
            _invalidator);
      }

      oatpp::async::CoroutineStarterForResult<
         const oatpp::provider::ResourceHandle<oatpp::data::stream::IOStream>&> getAsync() override
      {
         return _inner->getAsync();
      }

      void stop() override
      {
         _inner->stop();
      }

   private:
      std::shared_ptr<oatpp::network::ServerConnectionProvider> _inner;
      std::shared_ptr<oatpp::provider::Invalidator<oatpp::data::stream::IOStream>> _innerInvalidator;
      std::shared_ptr<CWindowsClosingInvalidator> _invalidator;
   };
#endif

   std::shared_ptr<oatpp::network::ServerConnectionProvider> wrapTcpConnectionProvider(
      std::shared_ptr<oatpp::network::ServerConnectionProvider> provider)
   {
#if defined(WIN32) || defined(_WIN32)
      return std::make_shared<CWindowsClosingConnectionProvider>(std::move(provider));
#else
      return provider;
#endif
   }
}

CWebServer::CWebServer(const std::string& address,
                       unsigned short port,
                       bool useHttps,
                       unsigned short httpsPort,
                       const boost::filesystem::path& docRoot,
                       const boost::filesystem::path& httpsLocalCertificateFile,
                       const boost::filesystem::path& httpsPrivateKeyFile,
                       const std::string& restKeywordBase,
                       boost::shared_ptr<std::vector<boost::shared_ptr<rest::service::IRestService>>> restServices,
                       const std::string& webSocketKeywordBase,
                       const boost::shared_ptr<IAuthentication>& authentication,
                       const std::shared_ptr<i18n::ITranslator>& translator)
   : _restServices(std::move(restServices))
{
   oatpp::Environment::init();

   // HTTP
   const auto httpRouter = oatpp::web::server::HttpRouter::createShared();
   refreshWebPagesRoutes(httpRouter,
                         docRoot,
                         authentication);
   refreshRestRoutes(httpRouter,
                     restKeywordBase,
                     authentication);

   _httpConnectionHandler = oatpp::web::server::HttpConnectionHandler::createShared(httpRouter);

   _httpConnectionHandler->setErrorHandler(std::make_shared<CErrorHandler>());

   // Add CORS-enabling interceptors
   _httpConnectionHandler->addRequestInterceptor(std::make_shared<oatpp::web::server::interceptor::AllowOptionsGlobal>());
   _httpConnectionHandler->addResponseInterceptor(std::make_shared<oatpp::web::server::interceptor::AllowCorsGlobal>(
      "*",
      "GET, POST, OPTIONS, PATCH, PUT, DELETE",
      "DNT, User-Agent, X-Requested-With, If-Modified-Since, Cache-Control, Content-Type, Range, Authorization",
      "1728000"));

   if (useHttps)
   {
      // HTTPS
      const auto config = oatpp::openssl::Config::createDefaultServerConfigShared(httpsLocalCertificateFile.string(),
                                                                                  httpsPrivateKeyFile.string());
      const auto tcpProvider = wrapTcpConnectionProvider(
         oatpp::network::tcp::server::ConnectionProvider::createShared(
            {
               (address.empty() ? "0.0.0.0" : address).c_str(),
               httpsPort
            },
            false));
      _tcpConnectionProvider = oatpp::openssl::server::ConnectionProvider::createShared(
         config,
         tcpProvider);
   }
   else
   {
      // HTTP
      _tcpConnectionProvider = wrapTcpConnectionProvider(
         oatpp::network::tcp::server::ConnectionProvider::createShared(
            {
               (address.empty() ? "0.0.0.0" : address).c_str(),
               port
            }));
   }

   _server = std::make_shared<oatpp::network::Server>(_tcpConnectionProvider,
                                                      _httpConnectionHandler);

   // Websocket
   _websocketConnection = std::make_shared<CWebSocketInstanceListener>(translator);
   _websocketConnectionHandler = oatpp::websocket::ConnectionHandler::createShared();
   _websocketConnectionHandler->setSocketInstanceListener(_websocketConnection);
   httpRouter->route("GET",
                     std::string("/" + webSocketKeywordBase + "/v2").c_str(),
                     std::make_shared<CWebsocketRequestHandler>(_websocketConnectionHandler));

   start();
}

CWebServer::~CWebServer()
{
   stop();
   oatpp::Environment::destroy();
}

void CWebServer::start()
{
   _serverThread = std::thread([this]
   {
      _server->run();
   });
}

void CWebServer::stop()
{
   if (!_serverThread.joinable())
      return;

   YADOMS_LOG(debug) << "Stopping web server...";

   // Close websocket
   _websocketConnection->close();
   _websocketConnectionHandler->stop();

   // First, stop the ServerConnectionProvider so we don't accept any new connections
   YADOMS_LOG(debug) << "Stopping TCP connection provider...";
   _tcpConnectionProvider->stop();

   // Stop server if still running
   if (_server->getStatus() == oatpp::network::Server::STATUS_RUNNING)
   {
      YADOMS_LOG(debug) << "Stopping oatpp server...";
      _server->stop();
   }

   // Finally, stop the ConnectionHandler and wait until all running connections are closed
   YADOMS_LOG(debug) << "Stopping HTTP connection handler...";
   _httpConnectionHandler->stop();

   // Wait for thread stopped
   YADOMS_LOG(debug) << "Joining web server thread...";
   if (_serverThread.joinable())
      _serverThread.join();

   YADOMS_LOG(debug) << "Web server stopped";
}

void CWebServer::refreshWebPagesRoutes(const std::shared_ptr<oatpp::web::server::HttpRouter>& httpRouter,
                                       const boost::filesystem::path& docRoot,
                                       const boost::shared_ptr<IAuthentication>& authentication)
{
   const auto pagesFiles = std::make_shared<CHttpPages>(docRoot,
                                                        authentication);
   httpRouter->route("GET", "/", pagesFiles);

   routeAllFiles(docRoot, httpRouter, pagesFiles);
}

void CWebServer::routeAllFiles(const boost::filesystem::path& rootFolder,
                               const std::shared_ptr<oatpp::web::server::HttpRouter>& httpRouter,
                               const std::shared_ptr<CHttpPages>& pagesFiles)
{
   for (boost::filesystem::recursive_directory_iterator end, dir(rootFolder); dir != end; ++dir)
   {
      if (dir->status().type() == boost::filesystem::directory_file)
         continue;

      auto relativeUrl = relative(dir->path(), rootFolder).string();
#if _WIN32
      std::replace(relativeUrl.begin(), relativeUrl.end(), '\\', '/');
#endif
      httpRouter->route("GET", relativeUrl.c_str(), pagesFiles);
   }
}

void CWebServer::refreshRestRoutes(const std::shared_ptr<oatpp::web::server::HttpRouter>& httpRouter,
                                   const std::string& restKeywordBase,
                                   const boost::shared_ptr<IAuthentication>& authentication) const
{
   for (const auto& service : *_restServices)
   {
      for (const auto& endPoint : *service->endPoints())
      {
         static constexpr auto* RestApiVersion = "v2";
         httpRouter->route(ToString(endPoint->verb()).c_str(),
                           std::string("/" + restKeywordBase + "/" + RestApiVersion + "/" + endPoint->path()).c_str(),
                           std::make_shared<CRestRequestHandler>(endPoint->handler(),
                                                                 authentication));
      }
   }
}
