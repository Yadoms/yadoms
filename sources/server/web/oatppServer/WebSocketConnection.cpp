#include "stdafx.h"
#include "WebSocketConnection.h"
#include "WebsocketListener.h"
#include "notification/Helpers.hpp"
#include "notification/acquisition/Observer.hpp"
#include "notification/summary/Notification.hpp"
#include "notification/summary/Observer.hpp"

#include "shared/Log.h"
#include "shared/dateTime/Helper.h"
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

void CWebSocketConnection::onAfterCreate(const oatpp::websocket::WebSocket& socket,
                                         const std::shared_ptr<const ParameterMap>& params)
{
   ++_clientsCount;
   YADOMS_LOG(information) << "New websocket connection (Client count=" << _clientsCount << ")";

   _connectionThreads[&socket] = boost::thread([this, &socket]
   {
      handleConnectionThread(socket);
   });
}

void CWebSocketConnection::onBeforeDestroy(const oatpp::websocket::WebSocket& socket)
{
   --_clientsCount;
   YADOMS_LOG(information) << "Connection closed (Client count=" << _clientsCount << ")";

   std::scoped_lock lock(_connectionThreadsMutex);
   if (_connectionThreads.empty())
      return;
   if (auto& threadToStop = _connectionThreads.at(&socket);
      threadToStop.joinable())
   {
      threadToStop.interrupt();
      if (!threadToStop.try_join_for(boost::chrono::seconds(20)))
         YADOMS_LOG(warning) << "Was unable to stop Websocket connection thread properly";
   }
   _connectionThreads.erase(&socket);
}

void CWebSocketConnection::close()
{
   YADOMS_LOG(debug) << "Close all websocket connections...";

   std::scoped_lock lock(_connectionThreadsMutex);
   for (auto& [ws, thread] : _connectionThreads)
   {
      if (auto& threadToStop = thread; threadToStop.joinable())
         threadToStop.interrupt();
      else
         _connectionThreads.erase(ws);
   }

   for (auto& [websocket, thread] : _connectionThreads)
   {
      auto& threadToStop = thread;
      if (!threadToStop.joinable())
         continue;
      if (!threadToStop.try_join_for(boost::chrono::seconds(20)))
         YADOMS_LOG(warning) << "Was unable to stop Websocket connection thread properly";
   }
   _connectionThreads.clear();
}

void CWebSocketConnection::sendMessage(const std::string& message,
                                       const WebSocket& socket)
{
   //TODO gérer tous les send :
   // - eventLog ==> A remettre en place lorsque l'EventLogger aura été refactoré
   try
   {
      socket.sendOneFrameText(message);
   }
   catch (const std::runtime_error& exception)
   {
      YADOMS_LOG(error) << "Error posting on websocket : " << exception.what();
   }
}

void CWebSocketConnection::sendTimeSynchronization(const boost::posix_time::ptime& time,
                                                   const WebSocket& socket)
{
   shared::CDataContainer container;
   container.set("serverCurrentTime", time);
   sendMessage(container.serialize(),
               socket);
}

void CWebSocketConnection::sendNewAcquisition(const boost::shared_ptr<database::entities::CAcquisition>& newAcquisition,
                                              const WebSocket& socket)
{
   shared::CDataContainer container;
   container.set("newAcquisition", *newAcquisition);
   sendMessage(container.serialize(),
               socket);
}

void CWebSocketConnection::sendNewAcquisitionSummary(
   const std::vector<boost::shared_ptr<database::entities::CAcquisitionSummary>>& newAcquisitionSummary,
   const WebSocket& socket)
{
   shared::CDataContainer newAcquisitionSummaryContainer;
   newAcquisitionSummaryContainer.set("newAcquisitionSummary", newAcquisitionSummary);
   sendMessage(newAcquisitionSummaryContainer.serialize(),
               socket);
}

void CWebSocketConnection::sendDeviceCreated(const boost::shared_ptr<database::entities::CDevice>& device,
                                             const WebSocket& socket)
{
   shared::CDataContainer container;
   container.set("deviceCreated", device);
   sendMessage(container.serialize(),
               socket);
}

void CWebSocketConnection::sendDeviceDeleted(const boost::shared_ptr<database::entities::CDevice>& device,
                                             const WebSocket& socket)
{
   shared::CDataContainer container;
   container.set("deviceDeleted", device);
   sendMessage(container.serialize(),
               socket);
}

void CWebSocketConnection::sendKeywordCreated(const boost::shared_ptr<database::entities::CKeyword>& keyword,
                                              const WebSocket& socket)
{
   shared::CDataContainer container;
   container.set("keywordCreated", keyword);
   sendMessage(container.serialize(),
               socket);
}

void CWebSocketConnection::sendKeywordDeleted(const boost::shared_ptr<database::entities::CKeyword>& keyword,
                                              const WebSocket& socket)
{
   shared::CDataContainer container;
   container.set("keywordDeleted", keyword);
   sendMessage(container.serialize(),
               socket);
}

void CWebSocketConnection::sendTaskUpdate(const boost::shared_ptr<task::CInstanceNotificationData>& taskProgression,
                                          const WebSocket& socket)
{
   // Same properties as REST API v2 /tasks, plus exception and task data
   const auto task = shared::CDataContainer::make();
   task->set("uuid", taskProgression->getGuid());
   task->set("name", _translator->translate(taskProgression->getName(), {"todo"}));
   task->set("relatedComponent", taskProgression->getRelatedComponent());
   task->set("progression", taskProgression->getProgression());
   task->set("message", _translator->translate(taskProgression->getMessage(), {"todo"}));
   task->set("exception", taskProgression->getExceptionMessage());
   task->set("status", taskProgression->getStatus());
   task->set("creationDate", taskProgression->getCreationDate());
   if (!taskProgression->getEndDate().is_not_a_date_time())
      task->set("endDate", taskProgression->getEndDate());
   task->set("data", taskProgression->getTaskData());

   shared::CDataContainer container;
   container.set("taskUpdate", task);
   sendMessage(container.serialize(),
               socket);
}

void CWebSocketConnection::handleConnectionThread(const oatpp::websocket::WebSocket& socket)
{
   YADOMS_LOG_CONFIGURE("New Websocket connection " + shared::tools::CRandom::generateUUID())

   shared::event::CEventHandler eventHandler;
   socket.setListener(std::make_shared<CWebsocketListener>(eventHandler,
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
         sendTimeSynchronization(now,
                                 socket);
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
               socket.sendPing(std::string());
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
               socket.sendPong(std::string());
               break;
            }

         case kNewAcquisition:
            {
               const auto newAcquisition = eventHandler.getEventData<boost::shared_ptr<notification::acquisition::CNotification>>()->
                                                        getAcquisition();
               sendNewAcquisition(newAcquisition,
                                  socket);
               break;
            }
         case kDeviceCreated:
            {
               const auto device = eventHandler.getEventData<boost::shared_ptr<database::entities::CDevice>>();
               sendDeviceCreated(device,
                                 socket);
               break;
            }
         case kDeviceDeleted:
            {
               const auto device = eventHandler.getEventData<boost::shared_ptr<database::entities::CDevice>>();
               sendDeviceDeleted(device,
                                 socket);
               break;
            }
         case kKeywordCreated:
            {
               const auto keyword = eventHandler.getEventData<boost::shared_ptr<database::entities::CKeyword>>();
               sendKeywordCreated(keyword,
                                  socket);
               break;
            }
         case kKeywordDeleted:
            {
               const auto keyword = eventHandler.getEventData<boost::shared_ptr<database::entities::CKeyword>>();
               sendKeywordDeleted(keyword,
                                  socket);
               break;
            }
         case kNewAcquisitionSummary:
            {
               const auto newSummary = eventHandler.getEventData<boost::shared_ptr<notification::summary::CNotification>>()->
                                                    getAcquisitionSummaries();
               sendNewAcquisitionSummary(newSummary,
                                         socket);
               break;
            }

         case kTaskProgression:
            {
               const auto taskProgression = eventHandler.getEventData<boost::shared_ptr<task::CInstanceNotificationData>>();
               sendTaskUpdate(taskProgression,
                              socket);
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
                  YADOMS_LOG(debug) << "Receive new language preference : " << frame.get<std::string>("AcceptLanguage");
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
               sendTimeSynchronization(now,
                                       socket);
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
            socket.sendClose();
            socket.stopListening();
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
