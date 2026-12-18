#include "stdafx.h"
#include "FreeMobileSMS.h"
#include <plugin_cpp_api/ImplementationHelper.h>
#include "SmsKeyword.h"

#include <curlpp/Easy.hpp>
#include <curlpp/Infos.hpp>
#include <curlpp/cURLpp.hpp>
#include <curlpp/Options.hpp>
#include <shared/http/curlppHelpers.h>
#include <shared/plugin/yPluginApi/historization/MessageFormatter.h>
#include <shared/Log.h>

IMPLEMENT_PLUGIN(CFreeMobileSms)

std::string CFreeMobileSms::m_deviceName("sms");
std::string CFreeMobileSms::m_keywordName("sms");


CFreeMobileSms::CFreeMobileSms()
{
}

CFreeMobileSms::~CFreeMobileSms()
{
}

void CFreeMobileSms::doWork(boost::shared_ptr<yApi::IYPluginApi> api)
{
   //create device/keyword
   auto keyword(boost::make_shared<CSmsKeyword>(m_keywordName));

   if (!api->deviceExists(m_deviceName))
      api->declareDevice(m_deviceName, "smsDevice", "FreeMobile SMS Api");

   // Declare these sensors to Yadoms (devices and associated keywords) if not already declared
   if (!api->keywordExists(m_deviceName, keyword))
      api->declareKeyword(m_deviceName, keyword);

   // the main loop
   YADOMS_LOG(information) << "CFreeMobileSms is running";
   api->setPluginState(yApi::historization::EPluginState::kRunning);
   while (1)
   {
      // Wait for an event
      switch (api->getEventHandler().waitForEvents())
      {
      case yApi::IYPluginApi::kEventStopRequested:
      {
         YADOMS_LOG(information) << "Stop requested";
         api->setPluginState(yApi::historization::EPluginState::kStopped);
         return;
      }
      case yApi::IYPluginApi::kEventDeviceCommand:
      {
         // A command was received from Yadoms
         auto command = api->getEventHandler().getEventData<boost::shared_ptr<const yApi::IDeviceCommand>>();
         YADOMS_LOG(information) << "Command received from Yadoms :" << yApi::IDeviceCommand::toString(command);

         try
         {
            //parse the command data
            yApi::historization::CMessageFormatter msgInfo(command->getBody());


            if (msgInfo.isToProvided() && msgInfo.isBodyProvided())
            {
               //send sms
               sendSms(api, msgInfo.to(), msgInfo.body());
            }
            else if (!msgInfo.isToProvided())
            {
               YADOMS_LOG(error) << "SMS recipient ('to') not found in command data" << yApi::IDeviceCommand::toString(command);
            }
            else if (!msgInfo.isBodyProvided())
            {
               YADOMS_LOG(error) << "SMS content ('body') not found in command data" << yApi::IDeviceCommand::toString(command);
            }
         }
         catch (std::exception& e)
         {
            YADOMS_LOG(error) << "Fail to send command " << yApi::IDeviceCommand::toString(command) << ", error : " << e.what();
         }
         break;
      }
      default:
      {
         YADOMS_LOG(error) << "Unknown ou unsupported message id " << api->getEventHandler().getEventId();
         break;
      }
      }
   }
}


void CFreeMobileSms::sendSms(boost::shared_ptr<yApi::IYPluginApi> api,
                             const int recipientId,
                             const std::string& smsContent)
{
   try
   {
      //retrieve recipient parameters (login & key)
      auto userId = api->getRecipientValue(recipientId, "userId");
      auto key = api->getRecipientValue(recipientId, "apiKey");

      const auto uri = std::string("https://smsapi.free-mobile.fr/sendmsg?user=") + curlpp::escape(userId) +
                       "&pass=" + curlpp::escape(key) + "&msg=" + curlpp::escape(smsContent);
      curlpp::Easy request;
      request.setOpt<curlpp::options::Url>(uri);
      request.setOpt<curlpp::options::Timeout>(30L);
      request.setOpt<curlpp::options::FollowLocation>(true);
      shared::http::CCurlppHelpers::setProxy(request, uri);
      request.setOpt<curlpp::options::WriteFunction>([](char*, const size_t size, const size_t count)
      {
         return size * count;
      });
      request.perform();

      const auto statusCode = curlpp::infos::ResponseCode::get(request);
      YADOMS_LOG(information) << "HTTP " << statusCode;
      if (statusCode == 200)
      {
         YADOMS_LOG(information) << "SMS sent";
      }
      else
      {
         YADOMS_LOG(error) << "Fail to send SMS : HTTP " << statusCode;
      }
   }
   catch (std::exception& ex)
   {
      YADOMS_LOG(error) << "Error " << ex.what();
   }
   catch (...)
   {
      YADOMS_LOG(error) << "Unknown exception in sendSms";
   }
}

