#pragma once
#include <oatpp-websocket/ConnectionHandler.hpp>

#include "WebSocketClient.h"
#include "i18n/ITranslator.h"

namespace web::oatpp_server
{
   class CWebSocketInstanceListener final : public oatpp::websocket::ConnectionHandler::SocketInstanceListener
   {
   public:
      explicit CWebSocketInstanceListener(std::shared_ptr<i18n::ITranslator> translator);

      void onAfterCreate(const oatpp::websocket::WebSocket& socket,
                         const std::shared_ptr<const ParameterMap>& params) override;
      void onBeforeDestroy(const oatpp::websocket::WebSocket& socket) override;

      void close();

   private:
      static inline std::atomic_uint _clientsCount = 0;

      // Because oatpp::websocket::WebSocket and CWebSocketConnection have both their thread,
      // keep track of association to be able to stop both threads when a connection is lost or
      // Yadoms stops.
      std::recursive_mutex _clientsMutex;
      std::map<const oatpp::websocket::WebSocket*, std::shared_ptr<CWebSocketClient>> _clients;

      std::shared_ptr<i18n::ITranslator> _translator;
      std::vector<std::string> _acceptLanguage = {"en-EN"};
   };
}
