#pragma once
#include "IRestService.h"
#include "database/IDataProvider.h"
#include "communication/ISendMessageAsync.h"
#include "pluginSystem/Manager.h"

namespace web::rest::service
{
   class CDevice final : public IRestService
   {
   public:
      explicit CDevice(const boost::shared_ptr<database::IDataProvider>& dataProvider,
                       std::shared_ptr<pluginSystem::CManager> pluginManager,
                       boost::shared_ptr<dataAccessLayer::IDeviceManager> deviceManager,
                       boost::shared_ptr<dataAccessLayer::IKeywordManager> keywordManager,
                       communication::ISendMessageAsync& messageSender);

      CDevice(const CDevice&) = delete;
      CDevice(CDevice&&) = delete;
      CDevice& operator=(const CDevice&) = delete;
      CDevice& operator=(CDevice&&) = delete;

      ~CDevice() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      static bool isPluginStateDevice(const database::entities::CDevice& device);
      static bool isDeletableDevice(const database::entities::CDevice& device,
                                    int systemPluginId);
      boost::shared_ptr<IAnswer> getDevicesV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<shared::CDataContainer> getDeviceConfiguration(const boost::shared_ptr<database::entities::CDevice>& device,
                                                                       const std::vector<std::string>& locales) const;
      boost::shared_ptr<shared::CDataContainer> getDeviceConfigurationSchema(
         const boost::shared_ptr<database::entities::CDevice>& device,
         const std::vector<std::string>& locales) const;
      boost::shared_ptr<const shared::plugin::information::IInformation> findPluginInformation(
         const boost::shared_ptr<database::entities::CDevice>& device) const;
      boost::shared_ptr<shared::CDataContainer> getDeviceStaticConfigurationSchema(
         const boost::shared_ptr<database::entities::CDevice>& device,
         const std::vector<std::string>& locales) const;
      boost::shared_ptr<shared::CDataContainer> getDeviceDynamicConfigurationSchema(
         const boost::shared_ptr<database::entities::CDevice>& device,
         const std::vector<std::string>& locales) const;
      boost::shared_ptr<IAnswer> sendExtraQueryToDeviceV2(const boost::shared_ptr<IRequest>& request) const;
      std::string generateUniqueDeviceName(int pluginId) const;
      boost::shared_ptr<IAnswer> createDeviceV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> updateDeviceV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> deleteDeviceV2(const boost::shared_ptr<IRequest>& request) const;

      //-----------------------------------------
      ///\brief   Data provider
      //-----------------------------------------
      boost::shared_ptr<database::IDataProvider> _dataProvider;
      boost::shared_ptr<database::IDeviceRequester> _deviceRequester;

      //-----------------------------------------
      ///\brief   Plugin manager (required for some operations)
      //-----------------------------------------
      std::shared_ptr<pluginSystem::CManager> _pluginManager;

      //-----------------------------------------
      ///\brief   Device manager
      //-----------------------------------------
      boost::shared_ptr<dataAccessLayer::IDeviceManager> _deviceManager;

      //-----------------------------------------
      ///\brief   Keyword manager
      //-----------------------------------------
      boost::shared_ptr<dataAccessLayer::IKeywordManager> _keywordManager;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;

      //-----------------------------------------
      ///\brief   The send message interface
      //-----------------------------------------
      communication::ISendMessageAsync& _messageSender;
   };
}
