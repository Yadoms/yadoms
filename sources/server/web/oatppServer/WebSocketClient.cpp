#include "stdafx.h"
#include "WebSocketClient.h"

#include "WebsocketListener.h"
#include "notification/Helpers.hpp"
#include "notification/IObserver.h"
#include "notification/acquisition/Notification.hpp"
#include "notification/acquisition/Observer.hpp"
#include "notification/action/EventAction.hpp"
#include "notification/summary/Observer.hpp"
#include "shared/dateTime/Helper.h"
#include "shared/event/EventHandler.hpp"
#include "shared/tools/Random.h"

using namespace web::oatpp_server;

namespace
{
   enum WebSocketEvent
   {
      kPingTimer = shared::event::kUserFirstId,
      kOnPong,
      kPongTimeout,
      kOnPing,
      kNewAcquisition,
      kNewAcquisitionSummary,
      kDeviceCreated,
      kDeviceDeleted,
      kKeywordCreated,
      kKeywordDeleted,
      kReceived,
      kTimeSynchronization,
      kTaskProgression
   };
}


CWebSocketClient::CWebSocketClient(const oatpp::websocket::WebSocket& socket,
                                   const std::shared_ptr<i18n::ITranslator>& translator)
   : _translator(translator),
     _socket(socket),
     _thread([this]
     {
        handleConnectionThread();
     })
{
}

CWebSocketClient::~CWebSocketClient()
{
   if (!_thread.joinable())
      return;

   _thread.interrupt();
   if (!_thread.try_join_for(boost::chrono::seconds(5)))
      YADOMS_LOG(warning) << "Was unable to stop Websocket client thread properly";
}

void CWebSocketClient::sendMessage(const std::string& message) const
{
   //TODO gérer tous les send :
   // - eventLog ==> A remettre en place lorsque l'EventLogger aura été refactoré
   try
   {
      _socket.sendOneFrameText(message);
   }
   catch (const std::runtime_error& exception)
   {
      YADOMS_LOG(error) << "Error posting on websocket : " << exception.what();
   }
}

void CWebSocketClient::sendTimeSynchronization(const boost::posix_time::ptime& time) const
{
   shared::CDataContainer container;
   container.set("serverCurrentTime", time);
   sendMessage(container.serialize());
}

void CWebSocketClient::sendNewAcquisition(const boost::shared_ptr<database::entities::CAcquisition>& newAcquisition) const
{
   shared::CDataContainer container;
   container.set("newAcquisition", *newAcquisition);
   sendMessage(container.serialize());
}

void CWebSocketClient::sendNewAcquisitionSummary(
   const std::vector<boost::shared_ptr<database::entities::CAcquisitionSummary>>& newAcquisitionSummary) const
{
   shared::CDataContainer newAcquisitionSummaryContainer;
   newAcquisitionSummaryContainer.set("newAcquisitionSummary", newAcquisitionSummary);
   sendMessage(newAcquisitionSummaryContainer.serialize());
}

void CWebSocketClient::sendDeviceCreated(const boost::shared_ptr<database::entities::CDevice>& device) const
{
   shared::CDataContainer container;
   container.set("deviceCreated", device);
   sendMessage(container.serialize());
}

void CWebSocketClient::sendDeviceDeleted(const boost::shared_ptr<database::entities::CDevice>& device) const
{
   shared::CDataContainer container;
   container.set("deviceDeleted", device);
   sendMessage(container.serialize());
}

void CWebSocketClient::sendKeywordCreated(const boost::shared_ptr<database::entities::CKeyword>& keyword) const
{
   shared::CDataContainer container;
   container.set("keywordCreated", keyword);
   sendMessage(container.serialize());
}

void CWebSocketClient::sendKeywordDeleted(const boost::shared_ptr<database::entities::CKeyword>& keyword) const
{
   shared::CDataContainer container;
   container.set("keywordDeleted", keyword);
   sendMessage(container.serialize());
}

void CWebSocketClient::sendTaskUpdate(const boost::shared_ptr<task::CInstanceNotificationData>& taskProgression) const
{
   // Same properties as REST API v2 /tasks, plus exception and task data
   const auto task = shared::CDataContainer::make();
   task->set("uuid", taskProgression->getGuid());
   task->set("name", _translator->translate(taskProgression->getName(),
                                            _acceptLanguage));
   task->set("relatedComponent", taskProgression->getRelatedComponent());
   task->set("progression", taskProgression->getProgression());
   task->set("message", _translator->translate(taskProgression->getMessage(),
                                               _acceptLanguage));
   task->set("exception", taskProgression->getExceptionMessage());
   task->set("status", taskProgression->getStatus());
   task->set("creationDate", taskProgression->getCreationDate());
   if (!taskProgression->getEndDate().is_not_a_date_time())
      task->set("endDate", taskProgression->getEndDate());
   task->set("data", taskProgression->getTaskData());

   shared::CDataContainer container;
   container.set("taskUpdate", task);
   sendMessage(container.serialize());
}

void CWebSocketClient::handleConnectionThread()
{
   YADOMS_LOG_CONFIGURE("New Websocket connection " + shared::tools::CRandom::generateUUID())

   shared::event::CEventHandler eventHandler;
   _socket.setListener(std::make_shared<CWebsocketListener>(eventHandler,
                                                            kOnPong,
                                                            kOnPing,
                                                            kReceived));

   std::vector<boost::shared_ptr<notification::IObserver>> observers;

   // Subscriptions
   // - new acquisitions
   auto acquisitionAction(boost::make_shared<notification::action::CEventAction<notification::acquisition::CNotification>>(
      eventHandler,
      kNewAcquisition));
   const auto newAcquisitionObserver(boost::make_shared<notification::acquisition::CObserver>(acquisitionAction));
   notification::CHelpers::subscribeCustomObserver(newAcquisitionObserver);
   observers.emplace_back(newAcquisitionObserver);
   // - new acquisition summaries
   const auto newAcquisitionSummaryObserver(boost::make_shared<notification::summary::CObserver>(
      boost::make_shared<notification::action::CEventAction<notification::summary::CNotification>>(
         eventHandler,
         kNewAcquisitionSummary)));
   notification::CHelpers::subscribeCustomObserver(newAcquisitionSummaryObserver);
   observers.emplace_back(newAcquisitionSummaryObserver);
   // - devices
   observers.push_back(notification::CHelpers::subscribeChangeObserver<database::entities::CDevice>(notification::change::EChangeType::kCreate,
      eventHandler,
      kDeviceCreated));
   observers.push_back(notification::CHelpers::subscribeChangeObserver<database::entities::CDevice>(notification::change::EChangeType::kDelete,
      eventHandler,
      kDeviceDeleted));
   // - keywords
   observers.push_back(notification::CHelpers::subscribeChangeObserver<database::entities::CKeyword>(notification::change::EChangeType::kCreate,
      eventHandler,
      kKeywordCreated));
   observers.push_back(notification::CHelpers::subscribeChangeObserver<database::entities::CKeyword>(notification::change::EChangeType::kDelete,
      eventHandler,
      kKeywordDeleted));
   // - tasks progression
   observers.push_back(notification::CHelpers::subscribeBasicObserver<task::CInstanceNotificationData>(eventHandler,
      kTaskProgression));

   // Ping timer
   const auto pingTimer = eventHandler.createTimer(kPingTimer,
                                                   shared::event::CEventTimer::EPeriodicity::kOneShot,
                                                   boost::posix_time::seconds(2));
   // Wait for pong timer
   const auto pongTimeoutTimer = eventHandler.createTimer(kPongTimeout,
                                                          shared::event::CEventTimer::EPeriodicity::kOneShot);

   // Time synchronization timer
   {
      const auto now = shared::currentTime::Provider().now();
      if (shared::dateTime::CHelper::nextMinuteOf(now) - now > boost::posix_time::seconds(2))
         sendTimeSynchronization(now);
      eventHandler.createTimePoint(kTimeSynchronization,
                                   shared::dateTime::CHelper::nextMinuteOf(now));
   }


   while (true)
   {
      try
      {
         switch (eventHandler.waitForEvents())
         {
         case kPingTimer:
            {
               _socket.sendPing(std::string());
               pongTimeoutTimer->start(boost::posix_time::seconds(200));

               break;
            }
         case kOnPong:
            {
               pongTimeoutTimer->stop();
               pingTimer->start();

               break;
            }
         case kPongTimeout:
            {
               YADOMS_LOG(error) << "No answer to ping";
               throw boost::thread_interrupted(); // NOLINT(hicpp-exception-baseclass)
            }
         case kOnPing:
            {
               _socket.sendPong(std::string());
               break;
            }

         case kNewAcquisition:
            {
               const auto newAcquisition = eventHandler.getEventData<boost::shared_ptr<notification::acquisition::CNotification>>()->
                                                        getAcquisition();
               sendNewAcquisition(newAcquisition);
               break;
            }
         case kDeviceCreated:
            {
               const auto device = eventHandler.getEventData<boost::shared_ptr<database::entities::CDevice>>();
               sendDeviceCreated(device);
               break;
            }
         case kDeviceDeleted:
            {
               const auto device = eventHandler.getEventData<boost::shared_ptr<database::entities::CDevice>>();
               sendDeviceDeleted(device);
               break;
            }
         case kKeywordCreated:
            {
               const auto keyword = eventHandler.getEventData<boost::shared_ptr<database::entities::CKeyword>>();
               sendKeywordCreated(keyword);
               break;
            }
         case kKeywordDeleted:
            {
               const auto keyword = eventHandler.getEventData<boost::shared_ptr<database::entities::CKeyword>>();
               sendKeywordDeleted(keyword);
               break;
            }
         case kNewAcquisitionSummary:
            {
               const auto newSummary = eventHandler.getEventData<boost::shared_ptr<notification::summary::CNotification>>()->
                                                    getAcquisitionSummaries();
               sendNewAcquisitionSummary(newSummary);
               break;
            }

         case kTaskProgression:
            {
               const auto taskProgression = eventHandler.getEventData<boost::shared_ptr<task::CInstanceNotificationData>>();
               sendTaskUpdate(taskProgression);
               break;
            }

         case kReceived:
            {
               if (const shared::CDataContainer frame(eventHandler.getEventData<const std::string>());
                  frame.exists("acquisitionFilter"))
               {
                  YADOMS_LOG(debug) << "Receive new acquisition filter : " << frame.getChild("acquisitionFilter.keywords")->serialize();
                  newAcquisitionObserver->resetKeywordIdFilter(frame.get<std::vector<int>>("acquisitionFilter.keywords"));
                  newAcquisitionSummaryObserver->resetKeywordIdFilter(frame.get<std::vector<int>>("acquisitionFilter.keywords"));
               }
               else if (frame.exists("AcceptLanguage"))
               {
                  YADOMS_LOG(debug) << "Receive new language preference : " << frame.getChild("AcceptLanguage")->serialize();
                  _acceptLanguage = frame.get<std::vector<std::string>>("AcceptLanguage");
               }
               else
               {
                  YADOMS_LOG(warning) << "Invalid received message : " << eventHandler.getEventData<const std::string>();
               }
               break;
            }
         case kTimeSynchronization:
            {
               const auto now = shared::currentTime::Provider().now();
               sendTimeSynchronization(now);
               eventHandler.createTimePoint(kTimeSynchronization,
                                            shared::dateTime::CHelper::nextMinuteOf(now));
               break;
            }
         default:
            {
               YADOMS_LOG(error) << "Invalid received event : " << eventHandler.getEventId() << ", ignored";
               break;
            }
         }
      }
      catch (const boost::thread_interrupted&)
      {
         try
         {
            _socket.sendClose();
            _socket.stopListening();
         }
         catch (const std::exception& e)
         {
            YADOMS_LOG(warning) << "Error while closing socket : " << e.what();
         }
         break;
      }
      catch (const std::exception& e)
      {
         YADOMS_LOG(error) << "Error in socket connection handling, " << e.what();
      }
   }

   for (const auto& observer : observers)
      notification::CHelpers::unsubscribeObserver(observer);

   YADOMS_LOG(debug) << "Websocket client lost";
}
