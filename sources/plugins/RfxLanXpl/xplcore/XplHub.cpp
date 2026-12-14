#include "stdafx.h"
#include "XplHub.h"
#include "XplHelper.h"
#include "XplMessage.h"
#include "XplHubConnectedPeripheral.h"
#include <shared/StringExtension.h>
#include <shared/ThreadBase.h>
#include <shared/currentTime/Provider.h>
#include <boost/asio/steady_timer.hpp>
#include <shared/Log.h>

namespace xplcore
{
   int CXplHub::ApplicationLifeCycleTimeout = 60;
   
   CXplHub::CXplHub(const std::string& localIPOfTheInterfaceToUse)
      : CThreadBase("XplHub"),
        m_socket(m_ioContext, boost::asio::ip::udp::v4()),
        m_stopHubRequested(false)
   {
      m_socket.set_option(boost::asio::socket_base::broadcast(true));
      m_socket.set_option(boost::asio::socket_base::reuse_address(true));
      m_socket.bind(boost::asio::ip::udp::endpoint(boost::asio::ip::address_v4::any(), CXplHelper::XplProtocolPort));
   }

   CXplHub::~CXplHub()
   {
      CXplHub::stop();
   }

   void CXplHub::stop()
   {
      m_stopHubRequested = true;
   }

   void CXplHub::doWork()
   {
      try
      {
         runCheckApplicationLifeCycleTimeout();
         while (!m_stopHubRequested) //we don't need locking here - connected is just a boolean
         {
            if (shared::currentTime::Provider().now() > m_nextHeartbeatTime)
            {
               //ensure that if not reconfigure, the next time it do not come here
               m_nextHeartbeatTime = boost::posix_time::max_date_time;
               checkApplicationLifeCycle();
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

            boost::this_thread::sleep(boost::posix_time::milliseconds(100)); //allow thread interrupt
         }
      }
      catch (boost::thread_interrupted&)
      {
      }
      catch (shared::exception::CException& ex)
      {
         YADOMS_LOG(error) << "The XPL hub fails. Unknown expcetion : " << ex.what() ;
      }
      YADOMS_LOG(information) << "Xpl Hub ends" ;
   }


   void CXplHub::onXplMessageReceived(CXplMessage& msg,
                                      const boost::asio::ip::udp::endpoint& sender)
   {
      //the message is successfully parsed
      YADOMS_LOG(information) << "Received From : " << msg.getSource().toString() << "  message= " << msg.getMessageSchemaIdentifier().toString() ;

      if (CXplMessageSchemaIdentifier::isHeartbeatApp(msg.getMessageSchemaIdentifier()))
      {
         //we've got an heartbeat we must manage the list
         //check if the remote-ip inckluded in the message, match on of local ip
         manageReceivedHeartbeatMessage(msg, sender);
      }
      //we rebrodcast the message to all known equipements
      broadcastMessage(msg);
   }


   void CXplHub::manageReceivedHeartbeatMessage(const CXplMessage& hbeatMessage,
                                                const boost::asio::ip::udp::endpoint& sender)
   {
      //When the hub receives a hbeat.app or config.app message, the hub should extract the "remote-ip" value 
      //from the message body and compare the IP address with the list of addresses the hub is currently bound 
      //to for the local computer. If the address does not match any local addresses, 
      //the packet moves on to the delivery/rebroadcast step.
      //TODO : manage the "config.app" message (from above comment)

      YADOMS_LOG(information) << "Heartbeat message received" ;
      //we check if we already known this periph
      try
      {
         const unsigned short port = std::stoul(hbeatMessage.getBodyValue("port"));
         const auto interval = std::stoi(hbeatMessage.getBodyValue("interval"));

         size_t i = 0;

         while ((i < m_discoveredPeripherals.size()) && (port != m_discoveredPeripherals[i]->getPortNumber()))
         {
            i++;
         }

         if (i < m_discoveredPeripherals.size())
         {
            //we already known the peripheral, so we update its interval and its last time seen
            YADOMS_LOG(information) << "Update peripheral information";
            m_discoveredPeripherals[i]->setInterval(interval);
            m_discoveredPeripherals[i]->updateLastTimeSeenFromNow();
         }
         else
         {
            try
            {
               //it's a new peripheral, so we add it to the list
               YADOMS_LOG(information) << "New peripheral";
               m_discoveredPeripherals.push_back(boost::make_shared<CXplHubConnectedPeripheral>(m_ioContext,
                  sender,
                  port,
                  interval,
                  hbeatMessage.getSource().toString()));
            }
            catch (std::exception & ex)
            {
               //it's a new peripheral, so we add it to the list
               YADOMS_LOG(error) << "Fail to add peripheral : " << ex.what();
            }
         }
      }
      catch (const std::exception&)
      {
         //it is not a hbeat request to be identified but to identify other service, we rebroadcast it
      }
   }


   void CXplHub::broadcastMessage(CXplMessage& msg)
   {
      for (auto i = m_discoveredPeripherals.begin(); i != m_discoveredPeripherals.end(); ++i)
      {
         try
         {
            (*i)->sendMessage(msg);
         }
         catch (std::exception& ex)
         {
            YADOMS_LOG(error) << "broadcastMessage failed : " << ex.what() ;
         }
         catch (...)
         {
            YADOMS_LOG(error) << "broadcastMessage failed : unknown exception" ;
         }
      }
   }


   void CXplHub::runCheckApplicationLifeCycleTimeout()
   {
      m_nextHeartbeatTime = shared::currentTime::Provider().now() + boost::posix_time::seconds(ApplicationLifeCycleTimeout);
   }

   void CXplHub::checkApplicationLifeCycle()
   {
      try
      {
         auto i = static_cast<int>(m_discoveredPeripherals.size()) - 1;
         while (i >= 0)
         {
            //we check inactivity using the rule : last seen time + (interval * 2) + 1 minutes < now then periph has died
            auto timeoutAt = m_discoveredPeripherals[i]->getLastTimeSeen() + boost::posix_time::minutes(m_discoveredPeripherals[i]->getInterval() * 2 + 1);

            if (timeoutAt < shared::currentTime::Provider().now())
            {
               //we must delete the peripheral
               YADOMS_LOG(information) << "Delete peripheral with port " << m_discoveredPeripherals[i]->getPortNumber() ;
               m_discoveredPeripherals.erase(m_discoveredPeripherals.begin() + i);
            }
            i--;
         }
      }
      catch (std::exception const& e)
      {
         YADOMS_LOG(error) << e.what() ;
      }

      //we relaunch the check in one minute
      runCheckApplicationLifeCycleTimeout();
   }
} // namespace xplcore


