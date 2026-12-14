#include "stdafx.h"
#include "XplServiceTask.h"
#include "XplMessage.h"
#include "XplMessageFactory.h"
#include "XplActor.h"
#include "XplHelper.h"
#include <shared/StringExtension.h>
#include <boost/random/mersenne_twister.hpp>
#include <boost/random/uniform_int_distribution.hpp>
#include <boost/asio/steady_timer.hpp>
#include <shared/Log.h>
#include <shared/tools/Random.h>


// A client send its data as broadcast on the XPL port,
// and listen on a certain port, given in its XPL frame.

// A hub is listening the XPL port, repeat all received data to the connected clients on their respective ports.

namespace xplcore
{
   CXplServiceTask::CXplServiceTask(const shared::CNetworkInterface& networkInterface,
                                    const std::string& vendorId,
                                    const std::string& deviceId,
                                    const std::string& instanceId,
                                    shared::event::CEventHandler* pHubFoundEventHandler,
                                    int hubFoundEventCode)
      : m_pHubFoundEventHandler(pHubFoundEventHandler),
        m_hubFoundEventCode(hubFoundEventCode),
        m_socket(m_ioContext),
        m_source(CXplActor::createActor(vendorId, deviceId, instanceId))
   {
      initializeConnector(networkInterface);
   }

   CXplServiceTask::~CXplServiceTask()
   {
      boost::system::error_code ec;
      m_socket.close(ec);
   }

   CXplActor CXplServiceTask::getActor() const
   {
      return m_source;
   }

   void CXplServiceTask::cancel()
   {
      m_isCancelled = true;
   }

   bool CXplServiceTask::isCancelled() const
   {
      return m_isCancelled;
   }


   void CXplServiceTask::runTask()
   {
      try
      {
         YADOMS_LOG(information) << "XplServiceTask : run" ;

         runHeartbeatSequenceIn(HeartbeatFrequencyDuringInitialDiscoveryPhase);

         while (!isCancelled()) //we don't need locking here - connected is just a boolean
         {
            if (shared::currentTime::Provider().now() > m_nextHeartbeatTime)
            {
               //ensure that if not reconfigure, the next time it do not come here
               m_nextHeartbeatTime = boost::posix_time::max_date_time;
               heartbeatSequence();
            }
            else
            {
               boost::array<char, 2048> receiveBuffer;
               boost::asio::ip::udp::endpoint sender;
               boost::system::error_code receiveEc;
               std::size_t bytesRead = 0;
               bool received = false;

               boost::asio::steady_timer timer(m_ioContext, std::chrono::seconds(1));
               timer.async_wait([&](const boost::system::error_code& ec) {
                  if (!ec)
                     m_socket.cancel();
               });

               m_socket.async_receive_from(
                  boost::asio::buffer(receiveBuffer), sender,
                  [&](const boost::system::error_code& ec, std::size_t len) {
                     receiveEc = ec;
                     bytesRead = len;
                     received = true;
                     timer.cancel();
                  });

               m_ioContext.restart();
               m_ioContext.run();

               if (!received || receiveEc == boost::asio::error::operation_aborted || bytesRead == 0)
               {
                  continue;
               }
               if (receiveEc)
               {
                  throw boost::system::system_error(receiveEc);
               }

               // Create an XplMsg object from the received data
               std::string data;
               std::copy(receiveBuffer.begin(), receiveBuffer.begin() + bytesRead, std::back_inserter(data));

               auto msg = CXplMessage::parse(data);
               onXplMessageReceived(msg, sender);
            }
         }
      }
      catch (boost::thread_interrupted&)
      {
      }
      catch (shared::exception::CException& ex)
      {
         YADOMS_LOG(error) << "The XplServiceTask fails. Unknown expcetion : " << ex.what();
      }

      YADOMS_LOG(information) << "XplServiceTask : stopped" ;
   }

   void CXplServiceTask::initializeConnector(const shared::CNetworkInterface& networkInterface)
   {
      m_hubHasBeenFound = false;
      m_startDate = shared::currentTime::Provider().now();

      //the localendpoint is determined from the network interface 
      //(take the ip from the interface and get an used port between 49152 and 65535 according to xpl documentation)
      auto port = shared::tools::CRandom::generate(49152, 65535);

      // This XPL socket only supports IPv4.
      if (!networkInterface.address.is_v4())
         throw std::runtime_error("The selected XPL network interface has no IPv4 address");
      m_localEndPoint = boost::asio::ip::udp::endpoint(networkInterface.address.to_v4(),
                                                       static_cast<std::uint16_t>(port));

      //the remote interface is just a broadcast one on xpl port
      m_remoteEndPoint = boost::asio::ip::udp::endpoint(boost::asio::ip::address_v4::broadcast(),
                                                        CXplHelper::XplProtocolPort);

      //we configure the socket
      YADOMS_LOG(information) << "CXplService : Remote EndPoint: " << m_remoteEndPoint << " on port : " << m_remoteEndPoint.port() ;
      YADOMS_LOG(information) << "CXplService : Try to bind local endPoint: " << m_localEndPoint << " on port : " << m_localEndPoint.port() ;
      m_socket.open(boost::asio::ip::udp::v4());
      m_socket.set_option(boost::asio::socket_base::reuse_address(true));
      m_socket.set_option(boost::asio::socket_base::broadcast(true));
      m_socket.bind(m_localEndPoint);
   }


   void CXplServiceTask::runHeartbeatSequenceIn(const int seconds)
   {
      m_nextHeartbeatTime = shared::currentTime::Provider().now() + boost::posix_time::seconds(seconds);
   }

   void CXplServiceTask::heartbeatSequence()
   {
      try
      {
         YADOMS_LOG(information) << "Send heartbeat" ;

         int heartbeatInterval;
         //depending on the mode we currently are we select the time to send another hbeat
         if (m_hubHasBeenFound)
         {
            //the hub have been found so we send a hbeat every 5 minutes to 30 minutes
            heartbeatInterval = HeartbeatFrequencyDuringNormalRun;
         }
         else
         {
            //the hub havn't been found for the moment
            auto diff = shared::currentTime::Provider().now() - m_startDate;
            if (diff.total_seconds() > HubDiscoveryTimeOut)
            {
               //the hub haven't been found in 2 minutes so we send a hbeat every 30 seconds
               heartbeatInterval = HeartbeatFrequencyDuringSecondDiscoveryPhase;
            }
            else
            {
               //the hub havn't been found for the moment
               heartbeatInterval = HeartbeatFrequencyDuringInitialDiscoveryPhase;
            }
         }


         //We send the hbeat
         //we set always the interval of HeartbeatInterval in the message
         auto msg = CXplMessageFactory::createHeartbeatAppMessage(m_source,
                                                                  HeartbeatInterval,
                                                                  m_localEndPoint.address().to_string(),
                                                                  m_localEndPoint.port());
         sendMessage(msg);

         //We relaunch the hbeat
         runHeartbeatSequenceIn(heartbeatInterval);
      }
      catch (std::exception& ex)
      {
         YADOMS_LOG(error) << "Send heartbeat fail. Exception : " << ex.what() ;
      }
      catch (...)
      {
         YADOMS_LOG(error) << "Send heartbeat failed, unkonown exception" ;
      }
   }


   void CXplServiceTask::onXplMessageReceived(CXplMessage& msg,
                                              const boost::asio::ip::udp::endpoint& sender)
   {
      //the message is successfully parsed
      YADOMS_LOG(information) << "Message received : " << msg.toString() ;

      //When the hub receives a hbeat.app or config.app message, the hub should extract the "remote-ip" value 
      //from the message body and compare the IP address with the list of addresses the hub is currently bound 
      //to for the local computer. If the address does not match any local addresses, 
      //the packet moves on to the delivery/rebroadcast step.
      if (CXplMessageSchemaIdentifier::isHeartbeatMessageSchemaIdentifier(msg.getMessageSchemaIdentifier()))
      {
         //we've got an heartbeat we must manage the list
         //check if the remote-ip inckluded in the message, match on of local ip
         manageReceivedHeartBeatMessage(msg, sender);
      }
      else
      {
         //it is a normal message, forward notification to subscribers
         notifySubscribers(msg);
      }
   }


   void CXplServiceTask::manageReceivedHeartBeatMessage(const CXplMessage& hbeatMessage,
                                                        const boost::asio::ip::udp::endpoint& sender)
   {
      if (CXplMessageSchemaIdentifier::isHeartbeatApp(hbeatMessage.getMessageSchemaIdentifier()))
      {
         //we've got an heartbeat if it's our hbeat and we are m_hubHasBeenFound = false we have found a hub
         try
         {
            const auto port = std::stoi(hbeatMessage.getBodyValue("port"));
            if ((!m_hubHasBeenFound) && (m_localEndPoint.address().to_string() == hbeatMessage.getBodyValue("remote-ip")) && (sender.port() == port))
            {
               YADOMS_LOG(information) << "Hub found on network : " << m_localEndPoint.address().to_string();
               m_hubHasBeenFound = true;

               if (m_pHubFoundEventHandler != nullptr)
                  m_pHubFoundEventHandler->postEvent(m_hubFoundEventCode);
            }
            else
            {
               //From another ip, nothing to do
            }
         }
         catch (const std::exception&)
         {
            //invalid heatbeat app message
         }
      }
      else if (CXplMessageSchemaIdentifier::isHeartbeatRequest(hbeatMessage.getMessageSchemaIdentifier()))
      {
         //it is a hbeat request from another client to get our information
         //for the moment we don't manage it (it is not mandatory)
         runHeartbeatSequenceIn(shared::tools::CRandom::generate(2, 6));
      }
      else
      {
         //another heartbeat which is neither app nor heartbeat
      }
   }


   void CXplServiceTask::subscribeForAllMessages(shared::event::CEventHandler* pEventHandler,
                                                 int eventTypeIdentifier,
                                                 bool continueChainingNotification)
   {
      auto subscribeAll(boost::make_shared<CXplMessageFilter>(CXplHelper::WildcardString));
      m_filteringSystem.push_back(FilterConfiguration(subscribeAll,
                                                      pEventHandler,
                                                      eventTypeIdentifier,
                                                      continueChainingNotification));
   }

   void CXplServiceTask::subscribeForAllMyMessages(shared::event::CEventHandler* pEventHandler,
                                                   int eventTypeIdentifier,
                                                   bool continueChainingNotification)
   {
      auto subscribeAllForMe(boost::make_shared<CXplMessageFilter>(CXplHelper::WildcardString, m_source.getVendorId(),
                                                                   m_source.getDeviceId(),
                                                                   m_source.getInstanceId(),
                                                                   CXplHelper::WildcardString,
                                                                   CXplHelper::WildcardString));
      m_filteringSystem.push_back(FilterConfiguration(subscribeAllForMe,
                                                      pEventHandler,
                                                      eventTypeIdentifier,
                                                      continueChainingNotification));
   }

   void CXplServiceTask::subscribeForMessages(const std::string& msgtype,
                                              const std::string& vendor,
                                              const std::string& device,
                                              const std::string& instance,
                                              const std::string& classId,
                                              const std::string& typeId,
                                              shared::event::CEventHandler* pEventHandler,
                                              int eventTypeIdentifier,
                                              bool continueChainingNotification)
   {
      auto filter(boost::make_shared<CXplMessageFilter>(msgtype,
                                                        vendor,
                                                        device,
                                                        instance,
                                                        classId,
                                                        typeId));
      m_filteringSystem.push_back(FilterConfiguration(filter,
                                                      pEventHandler,
                                                      eventTypeIdentifier,
                                                      continueChainingNotification));
   }

   void CXplServiceTask::subscribeForMessages(const std::string& filter,
                                              shared::event::CEventHandler* pEventHandler,
                                              int eventTypeIdentifier,
                                              bool continueChainingNotification)
   {
      auto msgfilter(boost::make_shared<CXplMessageFilter>(filter));
      m_filteringSystem.push_back(FilterConfiguration(msgfilter,
                                                      pEventHandler,
                                                      eventTypeIdentifier,
                                                      continueChainingNotification));
   }


   void CXplServiceTask::clearAllSubscriptions()
   {
      m_filteringSystem.clear();
   }


   //--------------------------------------------------------------
   /// \brief			Send notification to all configured subscribers
   /// \param [in]   message : The message to notify
   //--------------------------------------------------------------
   void CXplServiceTask::notifySubscribers(CXplMessage& msg)
   {
      auto atLeastOneNotificationSend = false;

      for (auto i = m_filteringSystem.begin(); i != m_filteringSystem.end(); ++i)
      {
         auto filter = i->get<0>();
         if (filter && filter->match(msg))
         {
            auto pEventHandler = i->get<1>();
            if (pEventHandler)
            {
               //send notification
               pEventHandler->postEvent<CXplMessage>(i->get<2>(), boost::ref(msg));

               //
               atLeastOneNotificationSend = true;

               //check for notification chaining
               bool continueNotificationChaining = i->get<3>();

               //if do not continue chaing, just break the foreach
               if (!continueNotificationChaining)
                  break;
            }
         }
      }

      if (!atLeastOneNotificationSend)
      {
         YADOMS_LOG(information) << "Message filtered" ;
      }
   }


   void CXplServiceTask::sendMessage(const CXplMessage& msg)
   {
      try
      {
         //bufferize data
         auto buf = msg.toString();

         //lock socket access
         boost::lock_guard<boost::mutex> lock(m_socketLocker);

         //send message
         m_socket.send_to(boost::asio::buffer(buf), m_remoteEndPoint);
      }
      catch (std::exception& ex)
      {
         YADOMS_LOG(error) << "Sending Message fail. Exception : " << ex.what() ;
      }
      catch (...)
      {
         YADOMS_LOG(error) << "Sending Message fail. Unknown exception" ;
      }
   }
} // namespace xplcore


