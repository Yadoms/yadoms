#include "stdafx.h"
#include "Sigfox.h"
#include <shared/event/EventTimer.h>
#include <plugin_cpp_api/ImplementationHelper.h>
#include <shared/plugin/yPluginApi/IExtraQuery.h>
#include <shared/Log.h>

// Use this macro to define all necessary to make your DLL a Yadoms valid plugin.
// Note that you have to provide some extra files, like package.json, and icon.png
// This macro also defines the static PluginInformations value that can be used by plugin to get information values

IMPLEMENT_PLUGIN(CSigfox)

CSigfox::CSigfox() :
   m_messageKeyword(boost::make_shared<yApi::historization::CText>("message",
                                                                   yApi::EKeywordAccessMode::kGetSet)),
   m_rssi(boost::make_shared<yApi::historization::CRssi>("rssi")),
   m_signalPower(boost::make_shared<yApi::historization::CSignalPower>("signalPower")),
   m_batteryLevel(boost::make_shared<yApi::historization::CBatteryLevel>("battery")),
   m_snr(boost::make_shared<specificHistorizers::CSNR>("snr")),
   m_keywordsData({ m_messageKeyword, m_rssi, m_snr, m_signalPower }),
   m_keywordsService({ m_rssi, m_batteryLevel, m_snr, m_signalPower })
{}

CSigfox::~CSigfox()
{}

// Event IDs
enum
{
   kDataReceived = yApi::IYPluginApi::kPluginFirstEventId // Always start from shared::event::CEventHandler::kUserFirstId
};

void CSigfox::doWork(boost::shared_ptr<yApi::IYPluginApi> api)
{
   YADOMS_LOG(information) << "Sigfox is starting...";

   m_configuration.initializeWith(api->getConfiguration());
   try {
      m_webServer = boost::make_shared<CSigfoxHTTPServer>(api->getEventHandler(),
                                                          kDataReceived,
                                                          m_configuration.getSocketPort());
      m_webServer->start();
   }
   catch (...)
   {
      YADOMS_LOG(information) << "Sigfox plugin is starting with v1.0 configuration";
   }

   try {
      api->setPluginState(yApi::historization::EPluginState::kRunning);
      YADOMS_LOG(information) << "Sigfox plugin is running" ;
   }
   catch (...)
   {
      api->setPluginState(yApi::historization::EPluginState::kCustom, "customLabels.pluginState.initializationError");
      YADOMS_LOG(error) << "Sigfox plugin initialization error..." ;
   }

   while (true)
   {
      // Wait for an event
      switch (api->getEventHandler().waitForEvents())
      {
      case yApi::IYPluginApi::kEventStopRequested:
         {
            YADOMS_LOG(information) << "Stop requested" ;
            api->setPluginState(yApi::historization::EPluginState::kStopped);
            return;
         }
      case yApi::IYPluginApi::kEventUpdateConfiguration:
      {
         try {
            api->setPluginState(yApi::historization::EPluginState::kCustom, "customLabels.pluginState.updateConfiguration");
            if (m_webServer) m_webServer->stop();
            onUpdateConfiguration(api, api->getEventHandler().getEventData<boost::shared_ptr<shared::CDataContainer>>());

            if (m_webServer)
            {
               m_webServer = boost::make_shared<CSigfoxHTTPServer>(api->getEventHandler(),
                                                                   kDataReceived,
                                                                   m_configuration.getSocketPort());
               m_webServer->start();
            }

            api->setPluginState(yApi::historization::EPluginState::kRunning);
         }
         catch (...)
         {
            YADOMS_LOG(information) << "Wrong configuration update";
         }
         break;
      }
      case yApi::IYPluginApi::kEventExtraQuery:
      {
         // Command was received from Yadoms
         // compatibility with Sigfox v1.0
         // now it's a local HTTP server => Sigfox v1.1
         auto extraQuery = api->getEventHandler().getEventData<boost::shared_ptr<yApi::IExtraQuery> >();
         if (extraQuery)
         {
            if (extraQuery->getData()->query() == "sigfox")
            {
               processIncomingMessage(api, extraQuery->getData()->data());
            }
         }
         extraQuery->sendSuccess(shared::CDataContainer::make());
         break;
      }
      case kDataReceived:
      {
         try {
            auto data = api->getEventHandler().getEventData<boost::shared_ptr<shared::CDataContainer>>();
            processIncomingMessage(api, data);
         }
         catch (std::exception &e)
         {
            YADOMS_LOG(error) << e.what();
         }
         break;
      }
      case yApi::IYPluginApi::kEventDeviceCommand:
      {
         // Command received from Yadoms
         break;
      }
      default:
         {
            YADOMS_LOG(error) << "Unknown message id" ;
            break;
         }
      }
   }
}

void CSigfox::processIncomingMessage(boost::shared_ptr<yApi::IYPluginApi> api, const boost::shared_ptr<shared::CDataContainer>& newMessage) const
{
   newMessage->printToLog(YADOMS_LOG(trace));

   try {
      std::string deviceName = newMessage->get<std::string>("device");
      std::string type = newMessage->get<std::string>("type");

      declareDevice(api, deviceName);

      YADOMS_LOG(information) << "Message received for device " << deviceName;


      // Configuration to the site https://backend.sigfox.com/

      // json string data format

      //{
      //   "type" : "data",
      //   "device" : "{device},
      //   "data" : "{data}"
      //}

      // json string service format

      //{
      //   "type" : "service",
      //   "device" : "{device},
      //   "rssi" : "{rssi}",
      //   "snr"  : "{snr"},
      //   "battery": "{batt}"
      //}

      // This part is common the two messages
      if ((type.compare("data") == 0) || (type.compare("service") == 0))
      {
         m_rssi->set(newMessage->get<double>("rssi"));
         m_snr->set(newMessage->get<double>("snr"));

         // For the signalStrength, we do a rule to normalize rssi to %.
         m_signalPower->set(boost::lexical_cast<int>((m_rssi->get() - m_configuration.getRssiMin()) * 100 / (m_configuration.getRssiMax() - m_configuration.getRssiMin())));
      }

      if (type.compare("data") == 0)
      {
         m_messageKeyword->set(newMessage->get<std::string>("data"));;

         api->historizeData(deviceName, m_keywordsData);
         YADOMS_LOG(information) << "historize a data message for " << deviceName;
      } else if (type.compare("service") == 0)
      {
         // the rule to normalize the battery level
         // Receive a voltage
         auto m_voltage = newMessage->get<double>("battery");
         m_batteryLevel->set(boost::lexical_cast<int>((m_voltage - m_configuration.getTensionMin()) * 100 / (m_configuration.getTensionMax() - m_configuration.getTensionMin())) );

         api->historizeData(deviceName, m_keywordsService);
         YADOMS_LOG(information) << "historize a service message for " << deviceName;
      }
   }
   catch (std::exception &e)
   {
      YADOMS_LOG(error) << "Error parsing the received message : " << e.what();
   }
}

void CSigfox::onUpdateConfiguration(boost::shared_ptr<yApi::IYPluginApi> api, const boost::shared_ptr<shared::CDataContainer>& newConfigurationData)
{
   // Configuration was updated
   YADOMS_LOG(information) << "Update configuration...";
   BOOST_ASSERT(!newConfigurationData->empty()); // newConfigurationData shouldn't be empty, or kEventUpdateConfiguration shouldn't be generated

   // Update configuration
   m_configuration.initializeWith(newConfigurationData);
}

void CSigfox::declareDevice(boost::shared_ptr<yApi::IYPluginApi> api, std::string deviceName) const
{
   // keywords list for declaration
   std::vector<boost::shared_ptr<const yApi::historization::IHistorizable> > m_keywordsDeclaration({ m_messageKeyword, m_rssi, m_batteryLevel, m_snr, m_signalPower });

   if (api->deviceExists(deviceName))
      return;

   std::string m_model = "";
   api->declareDevice(deviceName, deviceName, m_model, m_keywordsDeclaration);
}