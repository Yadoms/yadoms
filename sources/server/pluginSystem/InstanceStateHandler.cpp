#include "stdafx.h"
#include <shared/Log.h>
#include "InstanceStateHandler.h"

namespace pluginSystem
{
   CInstanceStateHandler::CInstanceStateHandler(boost::shared_ptr<const database::entities::CPlugin> instanceData,
                                                boost::shared_ptr<const shared::plugin::information::IInformation> pluginInformation,
                                                boost::shared_ptr<database::IPluginRequester> pluginRequester,
                                                boost::shared_ptr<IQualifier> qualifier,
                                                boost::shared_ptr<database::IPluginEventLoggerRequester> pluginEventLoggerRequester,
                                                boost::shared_ptr<dataAccessLayer::IAcquisitionHistorizer> acquisitionHistorizer,
                                                boost::function1<void, int> onPluginsStoppedFct,
                                                boost::shared_ptr<dataAccessLayer::IDeviceManager> deviceManager,
                                                boost::shared_ptr<dataAccessLayer::IKeywordManager> keywordManager)
      : m_instanceData(std::move(instanceData)),
        m_pluginInformation(std::move(pluginInformation)),
        m_pluginRequester(std::move(pluginRequester)),
        m_qualifier(std::move(qualifier)),
        m_pluginEventLoggerRequester(std::move(pluginEventLoggerRequester)),
        m_acquisitionHistorizer(std::move(acquisitionHistorizer)),
        m_onPluginsStoppedFct(std::move(onPluginsStoppedFct)),
        m_deviceManager(std::move(deviceManager)),
        m_keywordDataAccessLayer(std::move(keywordManager)),
        m_pluginStateKeywordId(pluginStateKeywordId()),
        m_pluginStateMessageIdKeywordId(pluginStateMessageIdKeywordId())
   {
   }

   void CInstanceStateHandler::onStart()
   {
      m_qualifier->signalLoad(m_pluginInformation);
      setState(shared::plugin::yPluginApi::historization::EPluginState::kRunning);
   }

   void CInstanceStateHandler::onFinish(int returnCode,
                                        const std::string& error)
   {
      if (returnCode == 0)
         signalNormalStop();
      else
         signalError(returnCode, error);
   }

   void CInstanceStateHandler::signalNormalStop()
   {
      YADOMS_LOG(information) << "Stop plugin instance #" << m_instanceData->Id();

      setState(shared::plugin::yPluginApi::historization::EPluginState::kStopped);

      m_qualifier->signalUnload(m_pluginInformation);

      m_onPluginsStoppedFct(m_instanceData->Id());
   }

   void CInstanceStateHandler::signalError(int returnCode,
                                           const std::string& error)
   {
      YADOMS_LOG(error) << "Stop plugin instance #" << m_instanceData->Id() << " because of error : " << error << ", return code = " << std::hex <<
         returnCode;

      setState(shared::plugin::yPluginApi::historization::EPluginState::kError, error);

      m_qualifier->signalCrash(m_pluginInformation, error);

      m_onPluginsStoppedFct(m_instanceData->Id());
   }

   void CInstanceStateHandler::signalStartError(const std::string& error)
   {
      YADOMS_LOG(error) << "Fail to start plugin instance #" << m_instanceData->Id() << " : " << error;

      setState(shared::plugin::yPluginApi::historization::EPluginState::kError, error);

      m_onPluginsStoppedFct(m_instanceData->Id());
   }

   void CInstanceStateHandler::setState(const shared::plugin::yPluginApi::historization::EPluginState& state,
                                        const std::string& customMessageId,
                                        const std::map<std::string, std::string>& customMessageData)
   {
      if (!customMessageId.empty() &&
         state != shared::plugin::yPluginApi::historization::EPluginState::kCustom &&
         state != shared::plugin::yPluginApi::historization::EPluginState::kError)
         YADOMS_LOG(warning) << "Custom message ID \"" << customMessageId << "\" will be ignored as state is " << state.toString();

      m_pluginStateKeyword->set(state);
      m_pluginStateMessage->setMessage(customMessageId, customMessageData);
      m_acquisitionHistorizer->saveData(m_pluginStateKeywordId, *m_pluginStateKeyword);
      m_acquisitionHistorizer->saveData(m_pluginStateMessageIdKeywordId, *m_pluginStateMessage);

      switch (state)
      {
      case shared::plugin::yPluginApi::historization::EPluginState::kErrorValue:
         recordPluginEvent(kError, std::string("error (") + customMessageId + ")");
         break;
      case shared::plugin::yPluginApi::historization::EPluginState::kStoppedValue:
         recordPluginEvent(kInfo, "stopped");
         break;
      case shared::plugin::yPluginApi::historization::EPluginState::kRunningValue:
         recordPluginEvent(kInfo, "started");
         break;
      case shared::plugin::yPluginApi::historization::EPluginState::kCustomValue:
         recordPluginEvent(kInfo, std::string("custom event (") + customMessageId + ")");
         break;
      default: break;
      }
   }

   int CInstanceStateHandler::pluginStateDeviceId() const
   {
      static const std::string PluginStateDeviceName("pluginState");

      if (!m_deviceManager->deviceExists(m_instanceData->Id(), PluginStateDeviceName))
         m_deviceManager->createDevice(m_instanceData->Id(), PluginStateDeviceName, m_instanceData->DisplayName() + " plugin state", "pluginstate",
                                       "Plugin state", shared::CDataContainer::make());

      return m_deviceManager->getDeviceInPlugin(m_instanceData->Id(), PluginStateDeviceName, true)->Id();
   }

   int CInstanceStateHandler::pluginStateKeywordId()
   {
      static const std::string PluginStateKeywordName("state");

      if (!m_pluginStateKeyword)
      {
         m_pluginStateKeyword = boost::make_shared<shared::plugin::yPluginApi::historization::CPluginState>(PluginStateKeywordName);

         if (!m_keywordDataAccessLayer->keywordExists(pluginStateDeviceId(), PluginStateKeywordName))
            m_keywordDataAccessLayer->addKeyword(pluginStateDeviceId(), *m_pluginStateKeyword);
      }

      return m_keywordDataAccessLayer->getKeyword(pluginStateDeviceId(), PluginStateKeywordName)->Id();
   }

   int CInstanceStateHandler::pluginStateMessageIdKeywordId()
   {
      static const std::string PluginStateMessageIdKeywordName("customMessageId");

      if (!m_pluginStateMessage)
      {
         m_pluginStateMessage = boost::make_shared<shared::plugin::yPluginApi::historization::CPluginStateMessage>(PluginStateMessageIdKeywordName);

         if (!m_keywordDataAccessLayer->keywordExists(pluginStateDeviceId(), PluginStateMessageIdKeywordName))
            m_keywordDataAccessLayer->addKeyword(pluginStateDeviceId(), *m_pluginStateMessage);
      }

      return m_keywordDataAccessLayer->getKeyword(pluginStateDeviceId(), PluginStateMessageIdKeywordName)->Id();
   }

   void CInstanceStateHandler::recordPluginEvent(PluginEventSeverity severity,
                                                 const std::string& message) const
   {
      database::entities::EEventType evenType;
      switch (severity)
      {
      case kError: evenType = database::entities::EEventType::kError;
         break;
      case kInfo: evenType = database::entities::EEventType::kInfo;
         break;
      default: // NOLINT(clang-diagnostic-covered-switch-default)
         {
            YADOMS_LOG(warning) << "Unknown plugin event severity type " << severity;
            evenType = database::entities::EEventType::kInfo; // Set a default value
            break;
         }
      }

      m_pluginEventLoggerRequester->addEvent(m_pluginInformation->getType(),
                                             m_pluginInformation->getVersion().toString(),
                                             evenType,
                                             message);
   }
} // namespace pluginSystem	
