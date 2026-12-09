#pragma once
#include <oatpp-websocket/ConnectionHandler.hpp>

#include "database/entities/Entities.h"
#include "i18n/ITranslator.h"
#include "shared/http/ssdp/Client.h"
#include "task/InstanceNotificationData.h"

namespace web::oatpp_server
{
   class CWebSocketClient final
   {
   public:
      CWebSocketClient(const oatpp::websocket::WebSocket& socket,
                       const std::shared_ptr<i18n::ITranslator>& translator);

      CWebSocketClient(const CWebSocketClient&) = delete;
      CWebSocketClient(CWebSocketClient&&) = delete;
      CWebSocketClient& operator=(const CWebSocketClient&) = delete;
      CWebSocketClient& operator=(CWebSocketClient&&) = delete;

      ~CWebSocketClient();

   private:
      void sendMessage(const std::string& message) const;
      void sendTimeSynchronization(const boost::posix_time::ptime& time) const;
      void sendNewAcquisition(const boost::shared_ptr<database::entities::CAcquisition>& newAcquisition) const;
      void sendNewAcquisitionSummary(const std::vector<boost::shared_ptr<database::entities::CAcquisitionSummary>>& newAcquisitionSummary) const;
      void sendDeviceCreated(const boost::shared_ptr<database::entities::CDevice>& device) const;
      void sendDeviceDeleted(const boost::shared_ptr<database::entities::CDevice>& device) const;
      void sendKeywordCreated(const boost::shared_ptr<database::entities::CKeyword>& keyword) const;
      void sendKeywordDeleted(const boost::shared_ptr<database::entities::CKeyword>& keyword) const;
      void sendTaskUpdate(const boost::shared_ptr<task::CInstanceNotificationData>& taskProgression) const;
      void handleConnectionThread();

      std::shared_ptr<i18n::ITranslator> _translator;

      const oatpp::websocket::WebSocket& _socket;

      boost::thread _thread; //TODo std::thread ?
      std::recursive_mutex _connectionThreadsMutex;

      std::vector<std::string> _acceptLanguage = {"en-EN"};
   };
}
