#include "stdafx.h"

#include "Manager.h"
#ifdef _DEBUG
#include "BasicQualifier.h"
#else
#include "IndicatorQualifier.h"
#endif
#include <shared/exception/InvalidParameter.hpp>
#include <shared/exception/EmptyResult.hpp>
#include <shared/exception/JSONParse.hpp>
#include <utility>
#include <shared/plugin/yPluginApi/historization/PluginState.h>

#include "Factory.h"

#include <shared/Log.h>
#include "PluginException.hpp"
#include "InvalidPluginException.hpp"
#include "DeviceConfigurationSchemaRequest.h"
#include "SetDeviceConfiguration.h"
#include "DeviceRemoved.h"
#include "task/plugins/ExtraQuery.h"

namespace pluginSystem
{
   CManager::CManager(const boost::shared_ptr<const IPathProvider>& pathProvider,
                      const shared::versioning::CSemVer& yadomsVersion,
                      const boost::shared_ptr<database::IDataProvider>& dataProvider,
                      const boost::shared_ptr<dataAccessLayer::IDataAccessLayer>& dataAccessLayer,
                      boost::shared_ptr<shared::ILocation> location,
                      boost::shared_ptr<task::CScheduler> taskScheduler,
                      std::shared_ptr<i18n::ITranslator> translator,
                      bool developperMode)
      : _factory(boost::make_shared<CFactory>(pathProvider,
                                              yadomsVersion,
                                              location,
                                              developperMode)),
        _dataProvider(dataProvider),
        _pluginDbTable(dataProvider->getPluginRequester()),
#ifdef _DEBUG
        _qualifier(boost::make_shared<CBasicQualifier>(dataProvider->getPluginEventLoggerRequester(),
                                                       dataAccessLayer->getEventLogger())),
#else
        _qualifier(boost::make_shared<CIndicatorQualifier>(dataProvider->getPluginEventLoggerRequester(), dataAccessLayer->getEventLogger())),
#endif
        _dataAccessLayer(dataAccessLayer),
        _taskScheduler(std::move(taskScheduler)),
        _translator(std::move(translator)),
        _location(std::move(location))
   {
   }

   CManager::~CManager()
   {
      try
      {
         stop();
      }
      catch (const std::exception& e)
      {
         YADOMS_LOG(error) << "Fail to stop plugin manager, " << e.what();
      }
      catch (...)
      {
         YADOMS_LOG(error) << "Fail to stop plugin manager, unknown error";
      }
   }

   void CManager::start(const boost::posix_time::time_duration& timeout)
   {
      if (_startCancelled)
         return;

      std::set<int> startedInstanceIds;

      // Start all plugin instances
      YADOMS_LOG(information) << "Start all plugin instances...";
      {
         boost::lock_guard lock(_runningInstancesMutex);

         // Initialize the plugin list (detect available plugins)
         updatePluginList();

         startAllInstances(startedInstanceIds);
      }

      if (_startCancelled)
         return;

      // Wait for instances started or timeout
      YADOMS_LOG(debug) << "All plugin instances are started, wait for running...";
      _startInstancesEventHandler.createTimePoint(kStartInstancesTimeoutId,
                                                  shared::currentTime::Provider().now() + timeout);
      while (!_startCancelled)
      {
         switch (_startInstancesEventHandler.waitForEvents(boost::posix_time::seconds(2)))
         {
         case kStartCancelledId:
            YADOMS_LOG(information) << "Plugin instances start cancelled";
            return;
         case kStartInstancesTimeoutId:
            YADOMS_LOG(warning) << "Timeout starting plugin instances : some instance(s) are not running";
            return;
         case shared::event::kTimeout: // Every 2 seconds
            for (auto it = startedInstanceIds.begin(); it != startedInstanceIds.end();)
            {
               const auto state = getInstanceState(*it);
               if (state == shared::plugin::yPluginApi::historization::EPluginState::kRunning)
               {
                  YADOMS_LOG(debug) << "Plugin instance " << *it << " is running";
                  it = startedInstanceIds.erase(it);
               }
               else if (state == shared::plugin::yPluginApi::historization::EPluginState::kError ||
                        state == shared::plugin::yPluginApi::historization::EPluginState::kStopped ||
                        !isInstanceRunning(*it))
               {
                  YADOMS_LOG(warning) << "Plugin instance " << *it << " failed to start or stopped (state=" << state.toString() << ")";
                  it = startedInstanceIds.erase(it);
               }
               else
                  ++it;
            }
            if (startedInstanceIds.empty())
            {
               YADOMS_LOG(information) << "All started instances are now running";
               return;
            }
            break;
         default: break;
         }
      }
   }

   void CManager::cancelStart()
   {
      _startCancelled = true;
      _startInstancesEventHandler.postEvent(kStartCancelledId);
   }

   void CManager::stop()
   {
      stopInstances();
   }

   void CManager::startAllInstances(std::set<int>& startedInstanceIds)
   {
      boost::lock_guard lock(_runningInstancesMutex);
      if (!_runningInstances.empty())
         throw shared::exception::CException(
            "Some plugins are already started, are you sure that manager was successfully stopped ?");

      if (!startInstances(getInstanceList(),
                          startedInstanceIds))
         YADOMS_LOG(error) << "One or more plugins failed to start, check plugins page for details";

      //start the internal plugin
      startInternalPlugin();
   }

   bool CManager::startInstances(const std::vector<boost::shared_ptr<database::entities::CPlugin>>& instances,
                                 std::set<int>& startedInstanceIds)
   {
      auto allInstancesStarted = true;
      for (const auto& instance : instances)
      {
         if (_startCancelled)
            break;

         try
         {
            if (instance->Category() == database::entities::EPluginCategory::kSystem)
               continue;

            if (!instance->AutoStart())
               continue;

            YADOMS_LOG(debug) << "Start plugin instance " << instance->Id() << "...";
            startInstance(instance->Id());
            startedInstanceIds.insert(instance->Id());
         }
         catch (CPluginException& ex)
         {
            YADOMS_LOG(error) << "Unable to start plugin " << instance->DisplayName() << "(" << ex.what() << "), skipped";
            allInstancesStarted = false;
         }
      }

      return allInstancesStarted;
   }

   void CManager::updatePluginList()
   {
      // Plugin directory have changed, so re-build available plugins list

      boost::lock_guard lock(_runningInstancesMutex);
      boost::lock_guard lock2(_availablePluginsMutex);
      _availablePlugins = _factory->findAvailablePlugins();
   }


   IFactory::AvailablePluginMap CManager::getPluginList() const
   {
      boost::lock_guard lock(_availablePluginsMutex);
      return _availablePlugins;
   }

   int CManager::getPluginQualityIndicator(const std::string& pluginName) const
   {
      boost::lock_guard lock(_availablePluginsMutex);

      if (_availablePlugins.find(pluginName) == _availablePlugins.end())
         throw CInvalidPluginException(pluginName); // Invalid plugin

      return _qualifier->getQualityLevel(_availablePlugins.at(pluginName));
   }

   int CManager::createInstance(const database::entities::CPlugin& data)
   {
      boost::lock_guard lock(_runningInstancesMutex);

      // First step, record instance in database, to get its ID
      const auto instanceId = _pluginDbTable->addInstance(data);

      // Next create instance
      startInstance(instanceId);

      return instanceId;
   }

   void CManager::deleteInstance(int instanceId)
   {
      try
      {
         const auto instanceData = _pluginDbTable->getInstance(instanceId);
         if (instanceData->Category() == database::entities::EPluginCategory::kSystem)
            return;

         // Stop plugin instance
         stopInstance(instanceId);

         // Remove in database
         boost::lock_guard lock(_runningInstancesMutex);
         _dataAccessLayer->getDeviceManager()->removeAllDeviceForPlugin(instanceId);
         _pluginDbTable->removeInstance(instanceId);

         // Remove logs
         try
         {
            remove_all(_factory->pluginLogFile(instanceId).parent_path());
         }
         catch (boost::filesystem::filesystem_error& ex)
         {
            YADOMS_LOG(warning) << "Unable to remove plugin log file " << ex.path1() << " : " << ex.what();
         }

         // Remove data path
         try
         {
            remove_all(_factory->pluginDataPath(instanceId));
         }
         catch (boost::filesystem::filesystem_error& ex)
         {
            YADOMS_LOG(warning) << "Unable to remove plugin instance data path " << ex.path1() << " : " << ex.what();
         }
      }
      catch (shared::exception::CException& e)
      {
         YADOMS_LOG(error) << "Unable to delete plugin (" << instanceId << ") : " << e.what();
         throw shared::exception::CInvalidParameter(std::to_string(instanceId));
      }
   }

   std::string CManager::getInstanceLog(int instanceId) const
   {
      try
      {
         //ensure instance exists
         auto instanceData = _pluginDbTable->getInstance(instanceId);

         const auto logFile(_factory->pluginLogFile(instanceId));

         if (!exists(logFile))
            throw shared::exception::CInvalidParameter(logFile.string());

         std::ifstream file(logFile.string().c_str());
         if (!file.is_open())
            throw shared::exception::CInvalidParameter(logFile.string());

         constexpr std::istreambuf_iterator<char> eos;
         return {std::istreambuf_iterator(file), eos};
      }
      catch (shared::exception::CException& e)
      {
         YADOMS_LOG(error) << "Unable to get instance log for id=(" << instanceId << ") : " << e.what();
         throw shared::exception::CInvalidParameter(std::to_string(instanceId));
      }
   }

   std::vector<boost::shared_ptr<database::entities::CPlugin>> CManager::getInstanceList(bool systemPluginIncluded) const
   {
      boost::lock_guard lock(_runningInstancesMutex);
      return _pluginDbTable->getInstances(systemPluginIncluded);
   }

   boost::shared_ptr<database::entities::CPlugin> CManager::getInstance(int instanceId) const
   {
      boost::lock_guard lock(_runningInstancesMutex);
      return _pluginDbTable->getInstance(instanceId);
   }

   boost::shared_ptr<IInstance> CManager::getRunningInstance(int instanceId) const
   {
      boost::lock_guard lock(_runningInstancesMutex);

      const auto instance = _runningInstances.find(instanceId);
      if (instance == _runningInstances.end())
         throw CPluginException(std::string("Plugin instance #")
            + std::to_string(instanceId)
            + " is not running");

      return instance->second;
   }

   void CManager::updateInstance(const database::entities::CPlugin& newData)
   {
      boost::lock_guard lock(_runningInstancesMutex);

      // Check for supported modifications
      if (!newData.Id.isDefined())
         throw shared::exception::CException("Update instance : instance ID was not provided");

      // First get old configuration from database
      const auto previousData = _pluginDbTable->getInstance(newData.Id());

      // Next, update configuration in database
      _pluginDbTable->updateInstance(newData);

      // Last, apply modifications
      if (newData.Configuration.isDefined()
         && previousData->Configuration() != newData.Configuration())
      // No need to notify configuration if instance was just enabled/disabled
      {
         // Configuration was updated, notify the instance if running
         if (_runningInstances.find(newData.Id()) != _runningInstances.end())
            _runningInstances[newData.Id()]->updateConfiguration(newData.Configuration());
      }
   }

   void CManager::startAllInstancesOfPlugin(const std::string& pluginName)
   {
      // Find instances to start
      std::vector<int> instancesToStart;
      const auto allInstances = getInstanceList();
      for (const auto& instance : allInstances)
      {
         if (boost::iequals(instance->Type(), pluginName) && instance->AutoStart())
            instancesToStart.push_back(instance->Id());
      }

      // Start all instances of this plugin
      for (const auto instanceToStart : instancesToStart)
         startInstance(instanceToStart);
   }

   std::vector<int> CManager::stopAllInstancesOfPlugin(const std::string& pluginName)
   {
      boost::lock_guard lock(_runningInstancesMutex);

      // Find instances to stop
      std::vector<int> instancesToStop;
      for (const auto& instance : _runningInstances)
      {
         if (instance.second && boost::iequals(instance.second->aboutPlugin()->getType(), pluginName))
            instancesToStop.push_back(instance.first);
      }

      // Stop all instances of this plugin
      for (const auto& instanceToStop : instancesToStop)
         requestStopInstance(instanceToStop);

      return instancesToStop;
   }

   void CManager::stopAllInstancesOfPluginAndWaitForStopped(const std::string& pluginName,
                                                            const boost::posix_time::time_duration& timeout)
   {
      YADOMS_LOG(debug) << "Stop all instances of " << pluginName << "...";
      auto instancesToStop = stopAllInstancesOfPlugin(pluginName);

      const auto endTime = shared::currentTime::Provider().now() + timeout;
      auto someInstancesStillRunning = true;
      while (someInstancesStillRunning && shared::currentTime::Provider().now() <= endTime)
      {
         //if any instance is still running just wait for another second
         someInstancesStillRunning = std::any_of(instancesToStop.begin(), instancesToStop.end(),
                                                 [this](int instance) { return this->isInstanceRunning(instance); });
         if (someInstancesStillRunning)
            boost::this_thread::sleep(boost::posix_time::seconds(1));
      }

      if (someInstancesStillRunning)
      {
         YADOMS_LOG(error) << "Unable to stop all instances of plugin " << pluginName << ", try to kill...";
         for (const auto instance : instancesToStop)
            if (isInstanceRunning(instance))
               killInstance(instance);

         boost::this_thread::sleep(boost::posix_time::seconds(1));

         // Check
         someInstancesStillRunning = std::any_of(instancesToStop.begin(), instancesToStop.end(),
                                                 [this](int instance) { return this->isInstanceRunning(instance); });
         if (someInstancesStillRunning)
            throw std::runtime_error(std::string("Unable to stop all instances of plugin ") + pluginName);
      }

      YADOMS_LOG(debug) << "All instances of " << pluginName << " are stopped";
   }

   void CManager::notifyDeviceRemoved(int deviceId) const
   {
      try
      {
         if (!_dataProvider->getDeviceRequester()->deviceExists(deviceId))
            return;

         if (_dataProvider->getDeviceRequester()->isDeviceBlacklisted(deviceId))
            return;

         const auto device = _dataProvider->getDeviceRequester()->getDevice(deviceId);
         const auto pluginInstanceId = device->PluginId();

         boost::lock_guard lock(_runningInstancesMutex);
         const auto instance(getRunningInstance(pluginInstanceId));

         YADOMS_LOG(debug) << "Send removed device notification on device " << device->Name() << " to plugin " <<
            instance->about()->DisplayName();

         if (instance->aboutPlugin()->getSupportDeviceRemovedNotification())
            instance->postDeviceRemoved(boost::make_shared<CDeviceRemoved>(device->Name(),
                                                                           device->Details()));
      }
      catch (CPluginException&)
      {
         YADOMS_LOG(debug) << "Try to notify plugin instance that device is removed, but instance is not running. Ignore request.";
      }
   }

   std::shared_ptr<i18n::ITranslator> CManager::translator() const
   {
      return _translator;
   }

   void CManager::startInstance(int instanceId)
   {
      try
      {
         auto instanceData(getInstance(instanceId));

         if (isInstanceRunning(instanceData->Id()))
            return; // Already started ==> nothing more to do

         YADOMS_LOG(information) << "Start plugin instance " << instanceData->DisplayName();

         // Create instance
         boost::lock_guard lock(_runningInstancesMutex);
         _runningInstances[instanceData->Id()] = _factory->createInstance(instanceData,
                                                                          _dataProvider,
                                                                          _dataAccessLayer,
                                                                          _qualifier,
                                                                          [this](int pluginInstanceId)
                                                                          {
                                                                             onPluginStopped(pluginInstanceId);
                                                                          });
      }
      catch (shared::exception::CEmptyResult& e)
      {
         std::ostringstream oss;
         oss << "Invalid plugin instance " << instanceId << ", element not found in database : " << e.what();
         YADOMS_LOG(error) << oss.str();
         throw CPluginException(oss.str());
      }
      catch (CInvalidPluginException& e)
      {
         std::ostringstream oss;
         oss << "Invalid plugin instance " << instanceId << ", because of an invalid plugin : " << e.what();
         YADOMS_LOG(error) << oss.str();
         throw CPluginException(oss.str());
      }
      catch (shared::exception::COutOfRange& e)
      {
         std::ostringstream oss;
         oss << "Invalid plugin instance " << instanceId << "configuration, out of range : " << e.what();
         YADOMS_LOG(error) << oss.str();
         throw CPluginException(oss.str());
      }
      catch (std::exception& e)
      {
         std::ostringstream oss;
         oss << "Unable to start instance " << instanceId << " : " << e.what();
         YADOMS_LOG(error) << oss.str();
         throw CPluginException(oss.str());
      }
      catch (...)
      {
         std::ostringstream oss;
         oss << "Unable to start instance " << instanceId << ", unknown error";
         YADOMS_LOG(error) << oss.str();
         throw CPluginException(oss.str());
      }
   }

   void CManager::stopInstances()
   {
      YADOMS_LOG(information) << "pluginSystem::CManager stop plugins...";

      {
         boost::lock_guard lock(_runningInstancesMutex);
         for (const auto& runningInstance : _runningInstances)
            requestStopInstance(runningInstance.first);
      }

      const auto timeout = shared::currentTime::Provider().now() + boost::posix_time::seconds(20);
      do
      {
         {
            boost::lock_guard lock(_runningInstancesMutex);
            if (_runningInstances.empty())
               break;
         }
         boost::this_thread::yield();
      }
      while (shared::currentTime::Provider().now() < timeout);

      {
         boost::lock_guard lock(_runningInstancesMutex);
         if (!_runningInstances.empty())
         {
            for (const auto& instance : _runningInstances)
               instance.second->kill();
         }
      }

      YADOMS_LOG(information) << "pluginSystem::CManager all plugins are stopped";
   }

   void CManager::requestStopInstance(int instanceId)
   {
      boost::lock_guard lock(_runningInstancesMutex);

      const auto instance = _runningInstances.find(instanceId);

      if (instance == _runningInstances.end())
         return; // Already stopped ==> nothing more to do

      instance->second->requestStop();
   }

   void CManager::killInstance(int instanceId)
   {
      boost::shared_ptr<IInstance> instance;
      {
         boost::lock_guard lock(_runningInstancesMutex);

         const auto instanceIt = _runningInstances.find(instanceId);

         if (instanceIt == _runningInstances.end())
            return; // Already stopped ==> nothing more to do

         instance = instanceIt->second;
      }

      // Kill can take time, don't lock the running instances list meanwhile
      instance->kill();
   }

   void CManager::stopInstance(int instanceId)
   {
      if (!isInstanceRunning(instanceId))
         return;

      requestStopInstance(instanceId);

      auto timeout = shared::currentTime::Provider().now() + boost::posix_time::seconds(10);
      do
      {
         {
            boost::lock_guard lock(_runningInstancesMutex);
            if (_runningInstances.find(instanceId) == _runningInstances.end())
               break;
         }
         boost::this_thread::yield();
      }
      while (shared::currentTime::Provider().now() < timeout);

      if (isInstanceRunning(instanceId))
      {
         YADOMS_LOG(warning) << "pluginSystem::CManager, instance #" << instanceId <<
            " didn't stop when requested. Will be killed.";
         killInstance(instanceId);
      }

      timeout = shared::currentTime::Provider().now() + boost::posix_time::seconds(20);
      do
      {
         {
            boost::lock_guard lock(_runningInstancesMutex);
            if (_runningInstances.find(instanceId) == _runningInstances.end())
               break;
         }
         boost::this_thread::yield();
      }
      while (shared::currentTime::Provider().now() < timeout);

      {
         boost::lock_guard lock(_runningInstancesMutex);
         if (_runningInstances.find(instanceId) != _runningInstances.end())
            throw CPluginException(std::string("pluginSystem::CManager, unable to stop instance #") + std::to_string(instanceId));
      }
   }

   void CManager::onPluginStopped(int pluginInstanceId)
   {
      boost::thread waitForPluginStoppedThread([this, pluginInstanceId]()
      {
         boost::lock_guard lock(_runningInstancesMutex);

         const auto pluginInstance = _runningInstances.find(pluginInstanceId);
         if (pluginInstance != _runningInstances.end())
            _runningInstances.erase(pluginInstance);
      });
   }

   void CManager::startInternalPlugin()
   {
      startInstance(_pluginDbTable->getSystemInstance()->Id());
   }

   bool CManager::isInstanceRunning(int instanceId) const
   {
      boost::lock_guard lock(_runningInstancesMutex);
      return _runningInstances.find(instanceId) != _runningInstances.end();
   }

   boost::shared_ptr<shared::CDataContainer> CManager::getInstanceFullState(int instanceId) const
   {
      if (!isInstanceRunning(instanceId))
      {
         // Instance is not running, so can be in error or stopped state
         boost::shared_ptr<database::entities::CDevice> device;
         try
         {
            // First find the pluginState device associated with the plugin
            device = _dataProvider->getDeviceRequester()->getDeviceInPlugin(instanceId, "pluginState");
         }
         catch (shared::exception::CEmptyResult&)
         {
            // Device doesn't exist, probably not supported by plugin. Plugin is then considered as stopped.
            auto defaultState = shared::CDataContainer::make();
            defaultState->set("state", shared::plugin::yPluginApi::historization::EPluginState::kStopped);
            return defaultState;
         }

         try
         {
            const auto stateKw = _dataProvider->getKeywordRequester()->getKeyword(device->Id, "state");
            const shared::plugin::yPluginApi::historization::EPluginState state(
               _dataProvider->getKeywordRequester()->getKeywordLastData(stateKw->Id));
            if (state == shared::plugin::yPluginApi::historization::EPluginState::kCustom
               || state == shared::plugin::yPluginApi::historization::EPluginState::kError)
            {
               // In error state
               const auto customMessageIdKw = _dataProvider
                                              ->getKeywordRequester()->getKeyword(device->Id, "customMessageId");
               const auto defaultState = shared::CDataContainer::make();
               defaultState->set("state", state);

               try
               {
                  const auto dc = shared::CDataContainer::make(
                     _dataProvider->getKeywordRequester()->getKeywordLastData(customMessageIdKw->Id));
                  defaultState->set("messageId", dc->getWithDefault("messageId", std::string()));
                  if (dc->exists("messageData"))
                     defaultState->set("messageData", dc->getChild("messageData"));
               }
               catch (shared::exception::CJSONParse&)
               {
                  // Last plugin state is not JSON-formatted, probably pure text
                  defaultState->set("messageId",
                                    _dataProvider->getKeywordRequester()->getKeywordLastData(customMessageIdKw->Id));
               }
               return defaultState;
            }

            // Normal stop
            const auto defaultState = shared::CDataContainer::make();
            defaultState->set("state", shared::plugin::yPluginApi::historization::EPluginState::kStopped);
            return defaultState;
         }
         catch (shared::exception::CEmptyResult&)
         {
            // pluginState keyword exist, but was never historized, so considered as stopped.
            const auto defaultState = shared::CDataContainer::make();
            defaultState->set("state", shared::plugin::yPluginApi::historization::EPluginState::kStopped);
            return defaultState;
         }
      }

      // Instance is running
      boost::shared_ptr<database::entities::CDevice> device;
      try
      {
         // First find the pluginState device associated with the plugin
         device = _dataProvider->getDeviceRequester()->getDeviceInPlugin(instanceId, "pluginState");
      }
      catch (shared::exception::CEmptyResult&)
      {
         // Device doesn't exist, probably not supported by plugin. Plugin is then considered as running.
         const auto defaultState = shared::CDataContainer::make();
         defaultState->set("state", shared::plugin::yPluginApi::historization::EPluginState::kRunning);
         return defaultState;
      }

      try
      {
         const auto stateKw = _dataProvider->getKeywordRequester()->getKeyword(device->Id, "state");
         const auto customMessageIdKw = _dataProvider
                                        ->getKeywordRequester()->getKeyword(device->Id, "customMessageId");
         const auto defaultState = shared::CDataContainer::make();
         defaultState->set("state", _dataProvider->getKeywordRequester()->getKeywordLastData(stateKw->Id));

         try
         {
            const auto dc = shared::CDataContainer::make(
               _dataProvider->getKeywordRequester()->getKeywordLastData(customMessageIdKw->Id));
            defaultState->set("messageId", dc->getWithDefault("messageId", std::string()));
            if (dc->exists("messageData"))
               defaultState->set("messageData", dc->getChild("messageData"));
         }
         catch (shared::exception::CJSONParse&)
         {
            // Last plugin state is not JSON-formatted, probably pure text
            defaultState->set("messageId",
                              _dataProvider->getKeywordRequester()->getKeywordLastData(customMessageIdKw->Id));
         }

         return defaultState;
      }
      catch (shared::exception::CEmptyResult&)
      {
         // pluginState keyword exist, but was never historized, so considered as unknown.
         const auto defaultState = shared::CDataContainer::make();
         defaultState->set("state", shared::plugin::yPluginApi::historization::EPluginState::kUnknown);
         return defaultState;
      }
   }

   shared::plugin::yPluginApi::historization::EPluginState CManager::getInstanceState(int instanceId) const
   {
      const auto fullState = getInstanceFullState(instanceId);
      return fullState->get<shared::plugin::yPluginApi::historization::EPluginState>("state");
   }

   void CManager::postCommand(int instanceId,
                              const boost::shared_ptr<const shared::plugin::yPluginApi::IDeviceCommand>& command) const
   {
      boost::lock_guard lock(_runningInstancesMutex);
      const auto instance(getRunningInstance(instanceId));

      YADOMS_LOG(debug) << "Send command " << shared::plugin::yPluginApi::IDeviceCommand::toString(command) <<
         " to plugin " << instance->about()->DisplayName();

      instance->postDeviceCommand(command);
   }

   std::string CManager::postExtraQuery(int instanceId,
                                        const boost::shared_ptr<shared::plugin::yPluginApi::IExtraQuery>& query) const
   {
      boost::lock_guard lock(_runningInstancesMutex);
      const auto instance(getRunningInstance(instanceId));

      YADOMS_LOG(debug) << "Send extra query " << query->getData()->query() << " to plugin " << instance->about()->DisplayName();

      const auto task(boost::make_shared<task::plugins::CExtraQuery>(instance, query));

      if (const auto [result, taskUid] = _taskScheduler->runTask(task);
         result)
         return taskUid;

      YADOMS_LOG(error) << "Fail to send extra query " << query->getData()->query() << " to plugin " << instance->about()->DisplayName();
      return {};
   }

   void CManager::postManuallyDeviceCreationRequest(int instanceId,
                                                    const boost::shared_ptr<shared::plugin::yPluginApi::IManuallyDeviceCreationRequest>& request)
   const
   {
      try
      {
         boost::lock_guard lock(_runningInstancesMutex);
         const auto instance = getRunningInstance(instanceId);

         YADOMS_LOG(debug) << "Send manually device (" << request->getData().getDeviceName() << ") creation request " <<
            " to plugin " << instance->about()->DisplayName();

         instance->postManuallyDeviceCreationRequest(request);
      }
      catch (CPluginException& e)
      {
         request->sendError(std::string("Error when requesting binding query ") + e.what());
      }
   }

   void CManager::postBindingQueryRequest(int instanceId,
                                          const boost::shared_ptr<shared::plugin::yPluginApi::IBindingQueryRequest>& request)
   const
   {
      try
      {
         boost::lock_guard lock(_runningInstancesMutex);
         const auto instance = getRunningInstance(instanceId);

         YADOMS_LOG(debug) << "Send binding query " << request->getData().getQuery() << " to plugin " << instance
            ->about()->
            DisplayName();

         instance->postBindingQueryRequest(request);
      }
      catch (CPluginException& e)
      {
         request->sendError(std::string("Error when requesting binding query ") + e.what());
      }
   }

   void CManager::postDeviceConfigurationSchemaRequest(int deviceId,
                                                       communication::callback::ISynchronousCallback<boost::shared_ptr<
                                                          shared::CDataContainer>>& callback) const
   {
      const auto device = _dataAccessLayer->getDeviceManager()->getDevice(deviceId);

      const boost::shared_ptr<shared::plugin::yPluginApi::IDeviceConfigurationSchemaRequest> request(
         boost::make_shared<CDeviceConfigurationSchemaRequest>(device->Name(),
                                                               callback));

      try
      {
         boost::lock_guard lock(_runningInstancesMutex);
         const boost::shared_ptr<IInstance> instance = getRunningInstance(device->PluginId);

         YADOMS_LOG(debug) << "Send DeviceConfigurationSchema request on device \"" << device->Name() << "\" to plugin "
            << instance->about()->DisplayName();

         instance->postDeviceConfigurationSchemaRequest(request);
      }
      catch (CPluginException& e)
      {
         request->sendError(std::string("Error when requesting DeviceConfigurationSchema on device ")
            + device->Name()
            + " : "
            + e.what());
      }
   }

   void CManager::postSetDeviceConfiguration(int deviceId,
                                             const boost::shared_ptr<shared::CDataContainer>& configuration) const
   {
      const auto device = _dataAccessLayer->getDeviceManager()->getDevice(deviceId);

      const auto command(boost::make_shared<CSetDeviceConfiguration>(device->Name(),
                                                                     configuration));

      boost::lock_guard lock(_runningInstancesMutex);
      const auto instance(getRunningInstance(device->PluginId()));

      YADOMS_LOG(debug) << "Set configuration to device \"" << device->Name() << "\" to plugin " <<
         instance->about()->DisplayName();

      instance->postSetDeviceConfiguration(command);
   }
} // namespace pluginSystem
