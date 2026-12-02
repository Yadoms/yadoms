#pragma once

#include "IRestService.h"
#include "database/IDataProvider.h"
#include "pluginSystem/Manager.h"
#include "communication/ISendMessageAsync.h"
#include "dateTime/TimeZoneDatabase.h"
#include "hardware/usb/IDevicesLister.h"
#include "i18n/Labels.h"

namespace web::rest::service
{
   class CPlugin final : public IRestService
   {
   public:
      explicit CPlugin(boost::shared_ptr<database::IDataProvider> dataProvider,
                       boost::shared_ptr<pluginSystem::CManager> pluginManager,
                       boost::shared_ptr<dataAccessLayer::IDeviceManager> deviceManager,
                       boost::shared_ptr<hardware::usb::IDevicesLister> usbDevicesLister,
                       boost::shared_ptr<dateTime::CTimeZoneDatabase> timezoneDatabase,
                       const boost::shared_ptr<task::CScheduler>& taskScheduler,
                       communication::ISendMessageAsync& messageSender,
                       bool developerMode);

      CPlugin(const CPlugin&) = delete;
      CPlugin(CPlugin&&) = delete;
      CPlugin& operator=(const CPlugin&) = delete;
      CPlugin& operator=(CPlugin&&) = delete;
      ~CPlugin() override = default;

      // IRestService implementation
      void configurePocoDispatcher(poco::CRestDispatcher& dispatcher) override;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      static const std::string& getRestKeyword();
      boost::shared_ptr<shared::serialization::IDataSerializable> getOnePluginV1(const std::vector<std::string>& parameters,
                                                                                 const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> getAllPluginsInstanceV1(const std::vector<std::string>& parameters,
                                                                                          const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> getAllPluginsInstanceWithStateV1(const std::vector<std::string>& parameters,
                                                                                                   const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> getAllPluginsInstanceForManualDeviceCreationV1(
         const std::vector<std::string>& parameters,
         const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> getAllAvailablePluginsV1(const std::vector<std::string>& parameters,
                                                                                           const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> getAllAvailablePluginsParameterizedV1(
         const std::vector<std::string>& parameters,
         const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> getAllAvailablePluginsWithPackageV1(
         const std::vector<std::string>& parameters,
         const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> sendExtraQuery(const std::vector<std::string>& parameters,
                                                                                 const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> sendDeviceExtraQueryV1(
         const std::vector<std::string>& parameters,
         const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> createPluginV1(const std::vector<std::string>& parameters,
                                                                                 const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> updatePluginV1(const std::vector<std::string>& parameters,
                                                                                 const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> deletePluginV1(const std::vector<std::string>& parameters,
                                                                                 const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> deleteAllPluginsV1(const std::vector<std::string>& parameters,
                                                                                     const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> getInstanceStateV1(const std::vector<std::string>& parameters,
                                                                                     const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> getInstanceRunningV1(
         const std::vector<std::string>& parameters,
         const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> getPluginDevicesV1(const std::vector<std::string>& parameters,
                                                                                     const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> startInstanceV1(const std::vector<std::string>& parameters,
                                                                                  const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> stopInstanceV1(const std::vector<std::string>& parameters,
                                                                                 const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> getInstanceLogV1(const std::vector<std::string>& parameters,
                                                                                   const std::string& requestContent) const;

      boost::shared_ptr<shared::serialization::IDataSerializable> createDeviceV1(const std::vector<std::string>& parameters,
                                                                                 const std::string& requestContent) const;

      boost::shared_ptr<shared::serialization::IDataSerializable> getBindingV1(const std::vector<std::string>& parameters,
                                                                               const std::string& requestContent) const;

      boost::shared_ptr<shared::serialization::IDataSerializable> transactionalMethodV1(poco::CRestDispatcher::CRestMethodHandler realMethod,
                                                                                        const std::vector<std::string>& parameters,
                                                                                        const std::string& requestContent) const;

      boost::shared_ptr<IAnswer> getAvailablePluginsV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getPluginsInstancesV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> createPluginsInstanceV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> updatePluginsInstanceV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> deletePluginsInstanceV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getPluginsInstancesLogV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getPluginsInstancesBindingV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> startPluginsInstanceV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> sendExtraQueryToPluginInstanceV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> stopPluginsInstanceV2(const boost::shared_ptr<IRequest>& request) const;


      std::string generateUniqueDeviceName(int pluginId) const;
      boost::shared_ptr<shared::CDataContainer> getPluginConfigurationSchema(
         const boost::shared_ptr<const shared::plugin::information::IInformation>& pluginInformation,
         const boost::shared_ptr<const shared::CDataContainer>& locales) const;
      boost::shared_ptr<shared::CDataContainer> getPluginExtraQueries(
         const boost::shared_ptr<const shared::plugin::information::IInformation>& pluginInformation,
         const boost::shared_ptr<const shared::CDataContainer>& locales) const;
      void applySystemBindings(
         const boost::shared_ptr<shared::CDataContainer>& schema,
         const boost::shared_ptr<const shared::plugin::information::IInformation>& pluginInformation) const;
      static std::string translatePluginFullState(const boost::shared_ptr<const shared::CDataContainer>& pluginLabels,
                                                  const std::vector<std::string>& acceptLanguages,
                                                  const boost::shared_ptr<const shared::CDataContainer>& fullState);

      boost::shared_ptr<const shared::plugin::information::IInformation> findPlugin(const std::string& pluginType) const;

      boost::shared_ptr<database::IDataProvider> _dataProvider;
      boost::shared_ptr<pluginSystem::CManager> _pluginManager;
      boost::shared_ptr<dataAccessLayer::IDeviceManager> _deviceManager;
      boost::shared_ptr<hardware::usb::IDevicesLister> _usbDevicesLister;
      boost::shared_ptr<dateTime::CTimeZoneDatabase> _timezoneDatabase;
      boost::shared_ptr<task::CScheduler> _taskScheduler;

      static inline const std::string RestKeyword = "plugin";

      communication::ISendMessageAsync& _messageSender;

      bool _developerMode;

      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;
   };
}
