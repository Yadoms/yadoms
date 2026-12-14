#include "stdafx.h"
#include "WebServer.h"

#include <utility>
#include <oatpp/Environment.hpp>
#include <oatpp/network/Server.hpp>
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

using namespace web::oatpp_server;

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
      _tcpConnectionProvider = oatpp::openssl::server::ConnectionProvider::createShared(
         config,
         {
            (address.empty() ? "0.0.0.0" : address).c_str(),
            httpsPort
         },
         false);
   }
   else
   {
      // HTTP
      _tcpConnectionProvider = oatpp::network::tcp::server::ConnectionProvider::createShared(
         {
            (address.empty() ? "0.0.0.0" : address).c_str(),
            port
         });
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

   // Close websocket
   _websocketConnection->close();
   _websocketConnectionHandler->stop();

   // First, stop the ServerConnectionProvider so we don't accept any new connections
   _tcpConnectionProvider->stop();

   // Stop server if still running
   if (_server->getStatus() == oatpp::network::Server::STATUS_RUNNING)
      _server->stop();

   // Finally, stop the ConnectionHandler and wait until all running connections are closed
   _httpConnectionHandler->stop();

   // Wait for thread stopped
   if (_serverThread.joinable())
      _serverThread.join();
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
