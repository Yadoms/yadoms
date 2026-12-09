#pragma once
#include <oatpp-websocket/ConnectionHandler.hpp>

#include "database/entities/Entities.h"
#include "i18n/ITranslator.h"
#include "shared/http/ssdp/Client.h"
#include "task/InstanceNotificationData.h"

namespace web::oatpp_server
{
   class CWebSocketConnection final : public oatpp::websocket::ConnectionHandler::SocketInstanceListener
   {
   public:
      void onAfterCreate(const oatpp::websocket::WebSocket& socket,
                         const std::shared_ptr<const ParameterMap>& params) override;
      void onBeforeDestroy(const oatpp::websocket::WebSocket& socket) override;

      void close();

   private:
      void sendMessage(const std::string& message,
                       const WebSocket& socket);
      void sendTimeSynchronization(const boost::posix_time::ptime& time,
                                   const WebSocket& socket);
      void sendNewAcquisition(const boost::shared_ptr<database::entities::CAcquisition>& newAcquisition,
                              const WebSocket& socket);
      void sendNewAcquisitionSummary(const std::vector<boost::shared_ptr<database::entities::CAcquisitionSummary>>& newAcquisitionSummary,
                                     const WebSocket& socket);
      void sendDeviceCreated(const boost::shared_ptr<database::entities::CDevice>& device,
                             const WebSocket& socket);
      void sendDeviceDeleted(const boost::shared_ptr<database::entities::CDevice>& device,
                             const WebSocket& socket);
      void sendKeywordCreated(const boost::shared_ptr<database::entities::CKeyword>& keyword,
                              const WebSocket& socket);
      void sendKeywordDeleted(const boost::shared_ptr<database::entities::CKeyword>& keyword,
                              const WebSocket& socket);
      void sendTaskUpdate(const boost::shared_ptr<task::CInstanceNotificationData>& taskProgression,
                          const WebSocket& socket);
      void handleConnectionThread(const oatpp::websocket::WebSocket& socket);

      static inline std::atomic_uint _clientsCount = 0;

      // Because oatpp::websocket::WebSocket and CWebSocketConnection have both their thread,
      // keep track of association to be able to stop both threads when a connection is lost or
      // Yadoms stops.
      std::recursive_mutex _connectionThreadsMutex;
      std::map<const oatpp::websocket::WebSocket*, boost::thread> _connectionThreads;

      std::shared_ptr<i18n::ITranslator> _translator;
      std::vector<std::string> _acceptLanguage = {"en-EN"};
   };
}
