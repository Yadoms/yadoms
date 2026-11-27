#include "stdafx.h"
#include "yPluginApiImplementation.h"
#include "YadomsInformation.h"
#include <shared/exception/EmptyResult.hpp>
#include <shared/Log.h>

namespace pluginSystem
{
   CYPluginApiImplementation::CYPluginApiImplementation(
      const boost::shared_ptr<const shared::plugin::information::IInformation>& pluginInformation,
      const boost::shared_ptr<const database::entities::CPlugin>& instanceData,
      boost::filesystem::path dataPath,
      const boost::shared_ptr<IInstanceStateHandler>& instanceStateHandler,
      const boost::shared_ptr<database::IDataProvider>& dataProvider,
      const boost::shared_ptr<dataAccessLayer::IDeviceManager>& deviceManager,
      const boost::shared_ptr<dataAccessLayer::IKeywordManager>& keywordDataAccessLayer,
      const boost::shared_ptr<dataAccessLayer::IAcquisitionHistorizer>& acquisitionHistorizer,
      const boost::shared_ptr<const shared::ILocation>& location,
      const shared::versioning::CSemVer& yadomsVersion)
      : _information(pluginInformation),
        _dataPath(std::move(dataPath)),
        _instanceData(instanceData),
        _instanceStateHandler(instanceStateHandler),
        _deviceManager(deviceManager),
        _keywordDataAccessLayer(keywordDataAccessLayer),
        _recipientRequester(dataProvider->getRecipientRequester()),
        _acquisitionHistorizer(acquisitionHistorizer),
        _location(location),
        _yadomsVersion(yadomsVersion)
   {
   }

   void CYPluginApiImplementation::setPluginState(const shared::plugin::yPluginApi::historization::EPluginState& state,
                                                  const std::string& customMessageId,
                                                  const std::map<std::string, std::string>& customMessageDataParams)
   {
      //convert map to dataContainer
      shared::CDataContainer dc;
      for (const auto& [key, value] : customMessageDataParams)
         dc.set(key, value);

      const auto customMessageDataSerialized = dc.serialize(); //use variable to allow use of reference parameter
      _instanceStateHandler->setState(state, customMessageId, customMessageDataSerialized);
   }

   void CYPluginApiImplementation::declareDevice(const std::string& device,
                                                 const std::string& type,
                                                 const std::string& model,
                                                 boost::shared_ptr<const shared::plugin::yPluginApi::historization::
                                                    IHistorizable> keyword,
                                                 boost::shared_ptr<shared::CDataContainer> details)
   {
      if (!deviceExists(device))
         _deviceManager->createDevice(getPluginId(), device, device, type, model, details);

      if (!keywordExists(device, keyword))
         declareKeyword(device, keyword);
   }

   void CYPluginApiImplementation::declareDevice(const std::string& device,
                                                 const std::string& type,
                                                 const std::string& model,
                                                 const std::vector<boost::shared_ptr<const shared::plugin::yPluginApi::
                                                    historization::IHistorizable>>&
                                                 keywords,
                                                 boost::shared_ptr<shared::CDataContainer> details)
   {
      if (!deviceExists(device))
         _deviceManager->createDevice(getPluginId(),
                                       device,
                                       device,
                                       type,
                                       model,
                                       details);

      declareKeywords(device, keywords);
   }

   std::vector<std::string> CYPluginApiImplementation::getAllDevices() const
   {
      return _deviceManager->getDevicesForPluginInstance(getPluginId());
   }

   bool CYPluginApiImplementation::deviceExists(const std::string& device) const
   {
      return _deviceManager->deviceExists(getPluginId(), device);
   }

   boost::shared_ptr<shared::CDataContainer> CYPluginApiImplementation::getDeviceConfiguration(const std::string& device) const
   {
      return _deviceManager->getDeviceInPlugin(getPluginId(), device, false)->Configuration;
   }

   void CYPluginApiImplementation::updateDeviceConfiguration(const std::string& device,
                                                             boost::shared_ptr<shared::CDataContainer> configuration) const
   {
      if (!deviceExists(device))
         throw shared::exception::CEmptyResult("Fail to update device configuration : device doesn't exist.");

      _deviceManager->updateDeviceConfiguration(_deviceManager->getDeviceInPlugin(getPluginId(), device, false)->Id(),
                                                 configuration);
   }

   boost::shared_ptr<shared::CDataContainer> CYPluginApiImplementation::getDeviceDetails(const std::string& device) const
   {
      return _deviceManager->getDeviceInPlugin(getPluginId(), device, false)->Details;
   }

   void CYPluginApiImplementation::updateDeviceDetails(const std::string& device,
                                                       boost::shared_ptr<shared::CDataContainer> details) const
   {
      if (!deviceExists(device))
         throw shared::exception::CEmptyResult("Fail to update device details : device doesn't exist.");

      _deviceManager->updateDeviceDetails(_deviceManager->getDeviceInPlugin(getPluginId(), device, false)->Id(),
                                           details);
   }

   std::string CYPluginApiImplementation::getDeviceModel(const std::string& device) const
   {
      return _deviceManager->getDeviceInPlugin(getPluginId(), device, true)->Model;
   }

   void CYPluginApiImplementation::updateDeviceModel(const std::string& device,
                                                     const std::string& model) const
   {
      if (!deviceExists(device))
         throw shared::exception::CEmptyResult("Fail to update device model : device doesn't exist.");

      _deviceManager->updateDeviceModel(_deviceManager->getDeviceInPlugin(getPluginId(), device, false)->Id(), model);
   }

   std::string CYPluginApiImplementation::getDeviceType(const std::string& device) const
   {
      return _deviceManager->getDeviceInPlugin(getPluginId(), device, true)->Type;
   }

   void CYPluginApiImplementation::updateDeviceType(const std::string& device,
                                                    const std::string& type) const
   {
      if (!deviceExists(device))
         throw shared::exception::CEmptyResult("Fail to update device type : device doesn't exist.");

      _deviceManager->updateDeviceType(_deviceManager->getDeviceInPlugin(getPluginId(), device, false)->Id(), type);
   }

   void CYPluginApiImplementation::updateDeviceState(const std::string& device,
                                                     const shared::plugin::yPluginApi::historization::EDeviceState&
                                                     state,
                                                     const std::string& customMessageId,
                                                     const std::map<std::string, std::string>& customMessageDataParams)
   const
   {
      if (!deviceExists(device))
         throw shared::exception::CEmptyResult("Fail to update device state : device doesn't exist.");

      //convert map to dataContainer
      boost::shared_ptr<shared::CDataContainer> dc = shared::CDataContainer::make();
      for (const auto& customMessageDataParam : customMessageDataParams)
         dc->set(customMessageDataParam.first, customMessageDataParam.second);

      _deviceManager->updateDeviceState(_deviceManager->getDeviceInPlugin(getPluginId(), device, false)->Id(), state,
                                         customMessageId, dc);
   }

   void CYPluginApiImplementation::removeDevice(const std::string& device)
   {
      if (!deviceExists(device))
         throw shared::exception::CEmptyResult("Fail to remove device : device doesn't exist.");

      _deviceManager->removeDevice(getPluginId(), device);
   }

   void CYPluginApiImplementation::declareKeyword(const std::string& device,
                                                  boost::shared_ptr<const shared::plugin::yPluginApi::historization::
                                                     IHistorizable> keyword,
                                                  boost::shared_ptr<shared::CDataContainer> details)
   {
      if (keywordExists(device, keyword))
         throw shared::exception::CEmptyResult(std::string("Fail to declare ")
            + keyword->getKeyword()
            + " keyword : keyword already exists");

      _keywordDataAccessLayer->addKeyword(_deviceManager->getDeviceInPlugin(getPluginId(), device, true)->Id(),
                                           *keyword, details);
   }

   void CYPluginApiImplementation::declareKeywords(const std::string& device,
                                                   const std::vector<boost::shared_ptr<const shared::plugin::yPluginApi
                                                         ::historization::IHistorizable>
                                                   >& keywords)
   {
      std::vector<boost::shared_ptr<const shared::plugin::yPluginApi::historization::IHistorizable>> keywordsToDeclare;

      for (const auto& keyword : keywords)
      {
         if (!keywordExists(device, keyword))
            keywordsToDeclare.push_back(keyword);
      }

      if (keywordsToDeclare.empty())
         return;

      _keywordDataAccessLayer->addKeywords(_deviceManager->getDeviceInPlugin(getPluginId(), device, true)->Id(),
                                            keywordsToDeclare);
   }

   bool CYPluginApiImplementation::keywordExists(const std::string& device,
                                                 const std::string& keyword) const
   {
      if (!deviceExists(device))
         throw shared::exception::CEmptyResult("Fail to check if keyword exists : owner device doesn't exist.");

      return _keywordDataAccessLayer->keywordExists(
         _deviceManager->getDeviceInPlugin(getPluginId(), device, true)->Id, keyword);
   }

   bool CYPluginApiImplementation::keywordExists(const std::string& device,
                                                 boost::shared_ptr<const shared::plugin::yPluginApi::historization::
                                                    IHistorizable> keyword) const
   {
      return keywordExists(device, keyword->getKeyword());
   }

   std::vector<std::string> CYPluginApiImplementation::getAllKeywords(const std::string& device) const
   {
      std::vector<std::string> keywordNames;
      auto keywords = _keywordDataAccessLayer->getKeywords(
         _deviceManager->getDeviceInPlugin(getPluginId(), device, true)->Id());
      std::transform(keywords.begin(), keywords.end(), std::back_inserter(keywordNames),
                     [](auto& k) -> std::string { return k->Name(); });
      return keywordNames;
   }

   void CYPluginApiImplementation::removeKeyword(const std::string& device,
                                                 const std::string& keyword)
   {
      if (!keywordExists(device, keyword))
         throw shared::exception::CEmptyResult(std::string("Fail to remove ")
            + keyword
            + " keyword : keyword doesn't exists");

      _keywordDataAccessLayer->removeKeyword(_deviceManager->getDeviceInPlugin(getPluginId(), device, true)->Id(),
                                              keyword);
   }

   std::string CYPluginApiImplementation::getRecipientValue(int recipientId,
                                                            const std::string& fieldName) const
   {
      const auto recipient = _recipientRequester->getRecipient(recipientId);

      // Search for from plugin fields
      for (auto& itField : recipient->Fields())
         if (itField->PluginType == _instanceData->Type && itField->FieldName == fieldName)
            return itField->Value;

      // If not found from plugin fields, looking for general fields
      for (auto& itField : recipient->Fields())
         if (itField->PluginType == "system" && itField->FieldName == fieldName)
            return itField->Value;

      throw shared::exception::CEmptyResult(std::string("Cannot retrieve field ")
         + fieldName
         + " for recipient Id "
         + std::to_string(recipientId)
         + " in database");
   }

   std::vector<int> CYPluginApiImplementation::findRecipientsFromField(const std::string& fieldName,
                                                                       const std::string& expectedFieldValue) const
   {
      auto recipients = _recipientRequester->findRecipientsFromField(fieldName, expectedFieldValue);
      std::vector<int> recipientIds;

      for (auto& recipient : recipients)
         recipientIds.push_back(recipient->Id);

      return recipientIds;
   }

   bool CYPluginApiImplementation::recipientFieldExists(const std::string& fieldName) const
   {
      return _recipientRequester->fieldExists(fieldName, getInformation()->getType());
   }


   void CYPluginApiImplementation::historizeData(const std::string& device,
                                                 boost::shared_ptr<const shared::plugin::yPluginApi::historization::
                                                    IHistorizable> data)
   {
      try
      {
         const auto deviceEntity = _deviceManager->getDeviceInPlugin(getPluginId(), device, true);
         if (!deviceEntity->Blacklist())
         {
            const auto keywordEntity = _keywordDataAccessLayer->getKeyword(deviceEntity->Id, data->getKeyword());
            if (!keywordEntity->Blacklist())
            {
               _acquisitionHistorizer->saveData(keywordEntity->Id, *data);
            }
            else
            {
               YADOMS_LOG(debug) << "Cannot historize data of blacklist keyword : " << keywordEntity->FriendlyName();
            }
         }
         else
         {
            YADOMS_LOG(debug) << "Cannot historize data of blacklist device : " << deviceEntity->FriendlyName();
         }
      }
      catch (shared::exception::CEmptyResult& e)
      {
         YADOMS_LOG(error) << "Error historizing data, device or keyword not found : " << e.what();
      }
   }

   void CYPluginApiImplementation::historizeData(const std::string& device,
                                                 const std::vector<boost::shared_ptr<const shared::plugin::yPluginApi::
                                                    historization::IHistorizable>>& dataVect)
   {
      try
      {
         std::vector<int> keywordIdList;

         const auto deviceEntity = _deviceManager->getDeviceInPlugin(getPluginId(), device, true);
         if (!deviceEntity->Blacklist())
         {
            std::vector<boost::shared_ptr<const shared::plugin::yPluginApi::historization::IHistorizable>>
               dataVectFilter;

            for (const auto& item : dataVect)
            {
               const auto keywordEntity = _keywordDataAccessLayer->getKeyword(deviceEntity->Id, item->getKeyword());
               if (!keywordEntity->Blacklist())
               {
                  keywordIdList.push_back(keywordEntity->Id);
                  dataVectFilter.push_back(item);
               }
               else
               {
                  YADOMS_LOG(debug) << "Cannot historize data of blacklist keyword : " << keywordEntity->FriendlyName();
               }
            }
            _acquisitionHistorizer->saveData(keywordIdList, dataVectFilter);
         }
         else
         {
            YADOMS_LOG(debug) << "Cannot historize data of blacklist device : " << deviceEntity->FriendlyName();
         }
      }
      catch (shared::exception::CEmptyResult& e)
      {
         YADOMS_LOG(error) << "Error historizing data, device or keyword not found : " << e.what();
      }
   }

   boost::shared_ptr<const shared::plugin::information::IInformation> CYPluginApiImplementation::getInformation() const
   {
      return _information;
   }

   boost::shared_ptr<shared::CDataContainer> CYPluginApiImplementation::getConfiguration()
   {
      return _instanceData->Configuration;
   }

   const boost::filesystem::path& CYPluginApiImplementation::getDataPath() const
   {
      return _dataPath;
   }

   shared::event::CEventHandler& CYPluginApiImplementation::getEventHandler()
   {
      BOOST_ASSERT(false); // No event handler required here
      static shared::event::CEventHandler evtHandler;
      return evtHandler;
   }

   boost::shared_ptr<const shared::plugin::information::IYadomsInformation> CYPluginApiImplementation::
   getYadomsInformation() const
   {
      return boost::make_shared<CYadomsInformation>(_location,
                                                    _yadomsVersion);
   }

   int CYPluginApiImplementation::getPluginId() const
   {
      return _instanceData->Id;
   }
} // namespace pluginSystem	
