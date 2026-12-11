#include "stdafx.h"
#include "WebSocketInstanceListener.h"

#include "shared/Log.h"

using namespace web::oatpp_server;


CWebSocketInstanceListener::CWebSocketInstanceListener(std::shared_ptr<i18n::ITranslator> translator)
   : _translator(std::move(translator))
{
}

void CWebSocketInstanceListener::onAfterCreate(const oatpp::websocket::WebSocket& socket,
                                               const std::shared_ptr<const ParameterMap>& params)
{
   ++_clientsCount;
   YADOMS_LOG(information) << "New websocket connection (Client count=" << _clientsCount << ")";

   std::scoped_lock lock(_clientsMutex);
   _clients[&socket] = std::make_shared<CWebSocketClient>(socket,
                                                          _translator);
}

void CWebSocketInstanceListener::onBeforeDestroy(const oatpp::websocket::WebSocket& socket)
{
   --_clientsCount;
   YADOMS_LOG(information) << "Connection closed (Client count=" << _clientsCount << ")";

   std::scoped_lock lock(_clientsMutex);
   if (_clients.empty())
      return;

   _clients.erase(&socket);
}

void CWebSocketInstanceListener::close()
{
   YADOMS_LOG(debug) << "Close all websocket connections...";

   std::scoped_lock lock(_clientsMutex);
   _clients.clear();
}
