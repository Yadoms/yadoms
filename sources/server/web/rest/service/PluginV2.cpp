#include "stdafx.h"
#include <utility>

#include "ConfigurationMerger.h"
#include "Plugin.h"
#include "RestEndPoint.h"
#include "stdafx.h"
#include "communication/callback/SynchronousCallback.h"
#include "i18n/ITranslator.h"
#include "pluginSystem/BindingQueryData.h"
#include "pluginSystem/ExtraQueryData.h"
#include "shared/exception/EmptyResult.hpp"
#include "tools/OperatingSystem.h"
#include "web/rest/CreatedAnswer.h"
#include "web/rest/ErrorAnswer.h"
#include "web/rest/Helpers.h"
#include "web/rest/NoContentAnswer.h"
#include "web/rest/SuccessAnswer.h"


using namespace web::rest::service;

CPlugin::CPlugin(boost::shared_ptr<database::IDataProvider> dataProvider,
                 std::shared_ptr<pluginSystem::CManager> pluginManager,
                 boost::shared_ptr<dataAccessLayer::IDeviceManager> deviceManager,
                 boost::shared_ptr<hardware::usb::IDevicesLister> usbDevicesLister,
                 boost::shared_ptr<dateTime::CTimeZoneDatabase> timezoneDatabase,
                 const boost::shared_ptr<task::CScheduler>& taskScheduler,
                 communication::ISendMessageAsync& messageSender,
                 bool developerMode)
   : _dataProvider(std::move(dataProvider)),
     _pluginManager(std::move(pluginManager)),
     _deviceManager(std::move(deviceManager)),
     _usbDevicesLister(std::move(usbDevicesLister)),
     _timezoneDatabase(std::move(timezoneDatabase)),
     _taskScheduler(taskScheduler),
     _messageSender(messageSender),
     _developerMode(developerMode)
{
}

boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> CPlugin::endPoints()
{
   if (_endPoints != nullptr)
      return _endPoints;

   _endPoints = boost::make_shared<std::vector<boost::shared_ptr<IRestEndPoint>>>();
   _endPoints->push_back(MAKE_ENDPOINT(kGet, "plugins", getAvailablePluginsV2));

   _endPoints->push_back(MAKE_ENDPOINT(kGet, "plugins-instances", getPluginsInstancesV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, "plugins-instances/{id}", getPluginsInstancesV2));

   _endPoints->push_back(MAKE_ENDPOINT(kPost, "plugins-instances", createPluginsInstanceV2));
   _endPoints->push_back(MAKE_ENDPOINT(kPatch, "plugins-instances/{id}", updatePluginsInstanceV2));
   _endPoints->push_back(MAKE_ENDPOINT(kDelete, "plugins-instances/{id}", deletePluginsInstanceV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, "plugins-instances/{id}/logs", getPluginsInstancesLogV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, "plugins-instances/{id}/binding/{query}", getPluginsInstancesBindingV2));
   _endPoints->push_back(MAKE_ENDPOINT(kPost, "plugins-instances/{id}/start", startPluginsInstanceV2));
   _endPoints->push_back(MAKE_ENDPOINT(kPost, "plugins-instances/{id}/stop", stopPluginsInstanceV2));
   _endPoints->push_back(MAKE_ENDPOINT(kPost, "plugins-instances/{id}/extra-query/{query}", sendExtraQueryToPluginInstanceV2));

   return _endPoints;
}

boost::shared_ptr<web::rest::IAnswer> CPlugin::getAvailablePluginsV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // Filter by type
      const auto types = request->queryParamAsList("byType");
      std::vector<boost::shared_ptr<const shared::plugin::information::IInformation>> foundPlugins;
      for (const auto& plugin : _pluginManager->getPluginList())
         if (types->empty() || types->find(plugin.second->getType()) != types->end())
            foundPlugins.push_back(plugin.second);

      if (foundPlugins.empty())
         return boost::make_shared<CNoContentAnswer>();

      // Pagination
      const auto page = request->queryParamExists("page")
                           ? boost::make_optional(static_cast<int>(std::stol(request->queryParam("page"))))
                           : boost::optional<int>();
      const auto pageSize = request->queryParamExists("perPage")
                               ? boost::make_optional(static_cast<int>(std::stol(request->queryParam("perPage"))))
                               : boost::optional<int>();
      const auto firstItem = (page && pageSize) ? *page * *pageSize : 0u;
      auto lastItem = 0;

      // Get requested props
      const auto props = request->queryParamAsList("prop");

      // Specific case for icon : icon can only be asked alone, and for only one plugin type
      if (!props->empty() && props->find("icon") != props->end())
      {
         if (props->size() != 1 || types->size() != 1 || foundPlugins.size() != 1)
            return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                    "icon can only be asked alone, and for only one plugin type");

         return boost::make_shared<CSuccessAnswer>(foundPlugins.at(0)->getPath() / "icon.png",
                                                   EContentType::kImagePng);
      }

      std::vector<boost::shared_ptr<shared::CDataContainer>> pluginEntries;
      for (const auto& plugin : foundPlugins)
      {
         try
         {
            auto pluginEntry = boost::make_shared<shared::CDataContainer>();

            const auto labels = plugin->getLabels(request->acceptLanguages());
            if (!labels->empty() && (props->empty() || props->find("name") != props->end()))
               pluginEntry->set("name", labels->get<std::string>("name"));
            if (!labels->empty() && (props->empty() || props->find("description") != props->end()))
               pluginEntry->set("description", labels->get<std::string>("description"));

            if (props->empty() || props->find("type") != props->end())
               pluginEntry->set("type", plugin->getType());
            if (props->empty() || props->find("version") != props->end())
               pluginEntry->set("version", plugin->getVersion().toString());
            if (props->empty() || props->find("author") != props->end())
               pluginEntry->set("author", plugin->getAuthor());
            if (props->empty() || props->find("url") != props->end())
               pluginEntry->set("url", plugin->getUrl());
            if (props->empty() || props->find("supportManuallyCreatedDevice") != props->end())
               pluginEntry->set("supportManuallyCreatedDevice", plugin->getSupportManuallyCreatedDevice());
            if (props->empty() || props->find("supportDeviceRemovedNotification") != props->end())
               pluginEntry->set("supportDeviceRemovedNotification", plugin->getSupportDeviceRemovedNotification());
            if (props->empty() || props->find("configuration") != props->end())
               pluginEntry->set("configuration", getPluginConfigurationSchema(plugin, labels));
            if (props->empty() || props->find("extraQueries") != props->end())
               pluginEntry->set("extraQueries", getPluginExtraQueries(plugin, labels));

            if (!pluginEntry->empty())
            {
               if (page && pageSize)
               {
                  if (lastItem >= firstItem && lastItem < (firstItem + *pageSize))
                     pluginEntries.push_back(pluginEntry);
                  ++lastItem;
               }
               else
               {
                  pluginEntries.push_back(pluginEntry);
               }
            }
         }
         catch (const std::exception& exception)
         {
            YADOMS_LOG(error) << "Fail to add plugin to available plugins list : " << exception.what();
         }
      }

      if (pluginEntries.empty())
         return boost::make_shared<CNoContentAnswer>();

      boost::optional<CPaging> paging;
      if (page && pageSize)
         paging = CPaging(*page, lastItem / *pageSize + 1, *pageSize);


      return CHelpers::formatGetMultiItemsAnswer(types->size() == 1,
                                                 pluginEntries,
                                                 "plugins",
                                                 paging);
   }

   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Fail to get available plugins : " << exception.what();

      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get available plugins");
   }
}

boost::shared_ptr<web::rest::IAnswer> CPlugin::getPluginsInstancesV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // ID
      const auto id = request->pathVariable("id", std::string());
      std::vector<boost::shared_ptr<database::entities::CPlugin>> instances;
      if (id.empty())
         instances = _pluginManager->getInstanceList(false);
      else
         instances.push_back(_pluginManager->getInstance(static_cast<int>(std::stol(id))));

      // Filtering
      if (request->queryParamExists("forManualDeviceCreation"))
      {
         auto pluginList = _pluginManager->getPluginList();
         instances.erase(std::remove_if(instances.begin(),
                                        instances.end(),
                                        [this, &pluginList](const auto& instance)
                                        {
                                           if (!_pluginManager->isInstanceRunning(instance->Id()))
                                              return true;

                                           const auto matchingInfo = pluginList.find(instance->Type());
                                           if (matchingInfo == pluginList.end() || !matchingInfo->second->getSupportManuallyCreatedDevice())
                                              return true;

                                           return false;
                                        }), instances.end());
      }

      // Pagination
      const auto page = request->queryParamExists("page")
                           ? boost::make_optional(static_cast<int>(std::stol(request->queryParam("page"))))
                           : boost::optional<int>();
      const auto pageSize = request->queryParamExists("perPage")
                               ? boost::make_optional(static_cast<int>(std::stol(request->queryParam("perPage"))))
                               : boost::optional<int>();
      const auto firstItem = (page && pageSize) ? *page * *pageSize : 0u;
      auto lastItem = 0;

      // Get requested props
      const auto props = request->queryParamAsList("prop");
      std::vector<boost::shared_ptr<shared::CDataContainer>> instancesEntries;
      for (const auto& instance : instances)
      {
         const auto pluginLabels = _pluginManager->getPluginList().at(instance->Type())->getLabels(request->acceptLanguages());

         auto instanceEntry = boost::make_shared<shared::CDataContainer>();
         if (props->empty() || props->find("id") != props->end())
            instanceEntry->set("id", instance->Id());
         if (props->empty() || props->find("displayName") != props->end())
            instanceEntry->set("displayName", instance->DisplayName());
         if (props->empty() || props->find("type") != props->end())
            instanceEntry->set("type", instance->Type());
         if (props->empty() || props->find("configuration") != props->end())
            instanceEntry->set("configuration",
                               CConfigurationMerger::mergeConfigurationAndSchema(
                                  *getPluginConfigurationSchema(findPlugin(instance->Type), pluginLabels),
                                  *instance->Configuration()));
         if (props->empty() || props->find("autoStart") != props->end())
            instanceEntry->set("autoStart", instance->AutoStart());
         if (props->empty() || props->find("category") != props->end())
            instanceEntry->set("category", instance->Category());
         if (props->empty() || props->find("state") != props->end())
            instanceEntry->set("state", _pluginManager->getInstanceState(instance->Id()));
         if (props->empty() || props->find("fullState") != props->end())
            instanceEntry->set("fullState", translatePluginFullState(pluginLabels,
                                                                     request->acceptLanguages(),
                                                                     _pluginManager->getInstanceFullState(instance->Id())));

         if (page && pageSize)
         {
            if (lastItem >= firstItem && lastItem < (firstItem + *pageSize))
               instancesEntries.push_back(instanceEntry);
            ++lastItem;
         }
         else
         {
            instancesEntries.push_back(instanceEntry);
         }
      }

      if (instancesEntries.empty())
         return boost::make_shared<CNoContentAnswer>();

      boost::optional<CPaging> paging;
      if (page && pageSize)
         paging = CPaging(*page, lastItem / *pageSize + 1, *pageSize);


      return CHelpers::formatGetMultiItemsAnswer(!id.empty(),
                                                 instancesEntries,
                                                 "instances",
                                                 paging);
   }

   catch (const std::exception& exception)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              std::string("Fail to get available instances (") + exception.what() + ")");
   }
}

boost::shared_ptr<web::rest::IAnswer> CPlugin::createPluginsInstanceV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      return CHelpers::transactionalMethodV2(
         request,
         _dataProvider,
         [this](const auto& req) -> boost::shared_ptr<IAnswer>
         {
            shared::CDataContainer pluginToCreate(req->body());
            if (pluginToCreate.exists("configuration"))
            {
               try
               {
                  const auto extractedConfiguration = CConfigurationMerger::extractConfiguration(
                     pluginToCreate.get<shared::CDataContainer>("configuration"));
                  pluginToCreate.remove("configuration");
                  pluginToCreate.set("configuration",
                                     extractedConfiguration);
               }
               catch (const std::exception& exception)
               {
                  YADOMS_LOG(error) << "Create device : fail to extract configuration " << exception.what();
                  YADOMS_LOG(debug) << "Configuration was " << req->body();
                  return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                          "Invalid configuration");
               }
            }

            database::entities::CPlugin plugin;
            plugin.fillFromContent(pluginToCreate);
            const auto idCreated = _pluginManager->createInstance(plugin);
            return boost::make_shared<CCreatedAnswer>("plugins-instances/" + std::to_string(idCreated));
         });
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to create plugin instance");
   }
}

boost::shared_ptr<web::rest::IAnswer> CPlugin::updatePluginsInstanceV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // ID
      const auto id = request->pathVariable("id", std::string());
      if (id.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "plugin-instance id was not provided");
      const auto instanceId = static_cast<int>(std::stol(id));

      shared::CDataContainer pluginToUpdate(request->body());
      if (pluginToUpdate.exists("configuration"))
      {
         try
         {
            const auto extractedConfiguration = CConfigurationMerger::extractConfiguration(
               pluginToUpdate.get<shared::CDataContainer>("configuration"));
            pluginToUpdate.remove("configuration");
            pluginToUpdate.set("configuration",
                               extractedConfiguration);
         }
         catch (const std::exception&) // NOLINT(bugprone-empty-catch)
         {
            // Fail to extract configuration ==> Consider that configuration is provided without schema and record as is
         }
      }

      database::entities::CPlugin instanceToUpdate;
      instanceToUpdate.fillFromContent(pluginToUpdate);
      instanceToUpdate.Id = instanceId;

      _pluginManager->updateInstance(instanceToUpdate);

      return boost::make_shared<CNoContentAnswer>();
   }
   catch (const shared::exception::CEmptyResult&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kNotFound,
                                              "Fail to update plugin instance : instance not found");
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to update plugin instance");
   }
}

boost::shared_ptr<web::rest::IAnswer> CPlugin::deletePluginsInstanceV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      return CHelpers::transactionalMethodV2(
         request,
         _dataProvider,
         [this](const auto& req) -> boost::shared_ptr<IAnswer>
         {
            // ID
            const auto id = req->pathVariable("id", std::string());
            if (id.empty())
               return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                       "plugin-instance id was not provided");
            const auto instanceId = static_cast<int>(std::stol(id));

            _pluginManager->deleteInstance(instanceId);

            return boost::make_shared<CNoContentAnswer>();
         });
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to delete plugin instance");
   }
}

boost::shared_ptr<web::rest::IAnswer> CPlugin::getPluginsInstancesLogV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // ID
      const auto id = request->pathVariable("id", std::string());
      if (id.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "plugin-instance id was not provided");
      const auto instanceId = static_cast<int>(std::stol(id));

      return boost::make_shared<CSuccessAnswer>(_pluginManager->getInstanceLog(instanceId));
   }

   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get available instances");
   }
}

boost::shared_ptr<web::rest::IAnswer> CPlugin::getPluginsInstancesBindingV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // ID
      const auto id = request->pathVariable("id", std::string());
      if (id.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "plugin-instance id was not provided");
      const auto instanceId = static_cast<int>(std::stol(id));

      // Query
      const auto query = request->pathVariable("query", std::string());
      if (query.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "binding query was not provided");

      //create a callback (allow waiting for result)              
      communication::callback::CSynchronousCallback<boost::shared_ptr<shared::CDataContainer>> cb;

      //create the data container to send to plugin
      const pluginSystem::CBindingQueryData data(query);

      //send request to plugin
      _messageSender.sendBindingQueryRequest(instanceId, data, cb);

      //wait for result
      switch (cb.waitForResult())
      {
      case communication::callback::CSynchronousCallback<boost::shared_ptr<shared::CDataContainer>>::kResult:
         {
            const auto res = cb.getCallbackResult();

            if (res.success)
               return boost::make_shared<CSuccessAnswer>(*res.result());

            return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                                    res.errorMessage);
         }

      case shared::event::kTimeout:
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                                 "The plugin did not respond");

      default:
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                                 "Unknown plugin result");
      }
   }

   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get available instances");
   }
}

boost::shared_ptr<web::rest::IAnswer> CPlugin::startPluginsInstanceV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // ID
      const auto id = request->pathVariable("id", std::string());
      if (id.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "plugin-instance id was not provided");
      const auto instanceId = static_cast<int>(std::stol(id));

      _pluginManager->startInstance(instanceId);

      shared::CDataContainer container;
      container.set("started", _pluginManager->isInstanceRunning(instanceId));
      return boost::make_shared<CSuccessAnswer>(container);
   }

   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get available instances");
   }
}

boost::shared_ptr<web::rest::IAnswer> CPlugin::sendExtraQueryToPluginInstanceV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // ID
      const auto id = request->pathVariable("id", std::string());
      if (id.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "plugin-instance id was not provided");
      const auto instanceId = static_cast<int>(std::stol(id));

      // Query
      const auto query = request->pathVariable("query", std::string());
      if (query.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "query to plugin-instance was not provided");

      auto queryData = request->body().empty()
                          ? shared::CDataContainer::make()
                          : shared::CDataContainer::make(request->body());

      const auto taskId = _messageSender.sendExtraQueryAsync(instanceId,
                                                             boost::make_shared<pluginSystem::CExtraQueryData>(query,
                                                                queryData));

      if (taskId.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                                 "Fail to get extra query task");

      return CHelpers::createLongRunningOperationAnswer(taskId);
   }

   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to send extra query");
   }
}

boost::shared_ptr<web::rest::IAnswer> CPlugin::stopPluginsInstanceV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // ID
      const auto id = request->pathVariable("id", std::string());
      if (id.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "plugin-instance id was not provided");
      const auto instanceId = static_cast<int>(std::stol(id));

      _pluginManager->stopInstance(instanceId);
      return boost::make_shared<CNoContentAnswer>();
   }

   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get available instances");
   }
}

boost::shared_ptr<shared::CDataContainer> CPlugin::getPluginConfigurationSchema(
   const boost::shared_ptr<const shared::plugin::information::IInformation>& pluginInformation,
   const boost::shared_ptr<const shared::CDataContainer>& locales) const
{
   if (pluginInformation->getConfigurationSchema()->empty())
      return shared::CDataContainer::make();

   auto schema = pluginInformation->getConfigurationSchema()->copy();

   if (!locales->empty() && locales->exists("configurationSchema"))
      schema->mergeFrom(locales->getChild("configurationSchema"));

   applySystemBindings(schema, pluginInformation);

   return schema;
}

boost::shared_ptr<shared::CDataContainer> CPlugin::getPluginExtraQueries(
   const boost::shared_ptr<const shared::plugin::information::IInformation>& pluginInformation,
   const boost::shared_ptr<const shared::CDataContainer>& locales) const
{
   const auto package = pluginInformation->getPackage();
   if (!package->exists("extraQueries"))
      return shared::CDataContainer::make();

   auto extraQueries = package->getChild("extraQueries");

   if (!locales->empty() && locales->exists("extraQueries"))
      extraQueries->mergeFrom(locales->getChild("extraQueries"));

   applySystemBindings(extraQueries, pluginInformation);

   return extraQueries;
}

void CPlugin::applySystemBindings(
   const boost::shared_ptr<shared::CDataContainer>& schema,
   const boost::shared_ptr<const shared::plugin::information::IInformation>& pluginInformation) const
{
   schema->replaceAllNodesByName(
      "__Binding__",
      [this, &pluginInformation](
      const boost::shared_ptr<const shared::CDataContainer>& bindingNode)-> boost::shared_ptr<shared::CDataContainer>
      {
         try
         {
            if (bindingNode->get<std::string>("type") != "system")
               return nullptr;

            const auto query = bindingNode->get<std::string>("query");

            if (query == "serialPorts")
               return CHelpers::getSerialPortsV2();
            if (query == "usbDevices")
            {
               std::vector<std::pair<int, int>> requestedUsbDevices;
               for (const auto& requestedDevice : bindingNode->get<std::vector<boost::shared_ptr<shared::CDataContainer>>>("content.oneOf"))
                  requestedUsbDevices.emplace_back(requestedDevice->get<int>("vendorId"),
                                                   requestedDevice->get<int>("productId"));

               const auto result = CHelpers::getUsbDevicesV2(requestedUsbDevices,
                                                             _usbDevicesLister);

               return CHelpers::getUsbDevicesV2(requestedUsbDevices,
                                                _usbDevicesLister);
            }
            if (query == "networkInterfaces")
               return CHelpers::getNetworkInterfacesV2(false);
            if (query == "networkInterfacesWithoutLoopback")
               return CHelpers::getNetworkInterfacesV2(true);
            if (query == "platformIsWindows")
            {
               auto result = shared::CDataContainer::make();
               result->set(bindingNode->get<std::string>("key"),
                           tools::COperatingSystem::getName() == "windows");
               return result;
            }
            if (query == "platformIsLinux")
            {
               auto result = shared::CDataContainer::make();
               result->set(bindingNode->get<std::string>("key"),
                           tools::COperatingSystem::getName() == "linux");
               return result;
            }
            if (query == "platformIsMac")
            {
               auto result = shared::CDataContainer::make();
               result->set(bindingNode->get<std::string>("key"),
                           tools::COperatingSystem::getName() == "mac");
               return result;
            }
            if (query == "supportedTimezones")
            {
               std::set<std::string> filter;
               if (bindingNode->exists("filter"))
               {
                  const auto requestedFilter = bindingNode->get<std::string>("filter");
                  char separator = '|';
                  for (const auto& t : boost::tokenizer<boost::char_separator<char>>(requestedFilter,
                                                                                     boost::char_separator<char>(&separator)))
                     filter.insert(t);
               }
               return CHelpers::getSupportedTimezonesV2(filter,
                                                        _timezoneDatabase);
            }
         }
         catch (const shared::exception::CInvalidParameter& exception)
         {
            throw std::runtime_error(
               "Fail to parse __Binding__ section of plugin " + pluginInformation->getType() + " : " + exception.what());
         }

         return nullptr;
      });
}

std::string CPlugin::translatePluginFullState(const boost::shared_ptr<const shared::CDataContainer>& pluginLabels,
                                              const std::vector<std::string>& acceptLanguages,
                                              const boost::shared_ptr<const shared::CDataContainer>& fullState) const
{
   if (pluginLabels->empty() || fullState->empty())
      return {};

   if (const auto state = fullState->get<shared::plugin::yPluginApi::historization::EPluginState>("state");
      state != shared::plugin::yPluginApi::historization::EPluginState::kError
      && state != shared::plugin::yPluginApi::historization::EPluginState::kCustom)
      return {};

   const auto messageId = fullState->get<std::string>("messageId");

   if (messageId.empty())
      return {};

   const auto messageData = fullState->getAsMap<std::string>("messageData");

   return _pluginManager->translator()->translate(messageId,
                                                  messageData,
                                                  acceptLanguages);
}

boost::shared_ptr<const shared::plugin::information::IInformation> CPlugin::findPlugin(const std::string& pluginType) const
{
   const auto plugins = _pluginManager->getPluginList();
   const auto plugin = std::find_if(
      plugins.begin(),
      plugins.end(),
      [&pluginType](const auto& pluginItem)
      {
         return pluginItem.second->getType() == pluginType;
      });

   if (plugin == plugins.end())
      throw std::runtime_error("Plugin configuration and schema merge : unable to find plugin");

   return plugin->second;
}
