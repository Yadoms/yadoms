#pragma once
#include <shared/plugin/yPluginApi/IYPluginApi.h>
#include <shared/plugin/information/IInformation.h>
#include <shared/DataContainer.h>
#include "dataAccessLayer/IAcquisitionHistorizer.h"
#include "dataAccessLayer/IDeviceManager.h"
#include "dataAccessLayer/IKeywordManager.h"
#include "database/entities/Entities.h"
#include "database/IDataProvider.h"
#include "IInstanceStateHandler.h"
#include "shared/ILocation.h"


namespace pluginSystem
{
   //-----------------------------------------------------
   ///\brief The IYPluginApi implementation
   //-----------------------------------------------------
   class CYPluginApiImplementation final : public shared::plugin::yPluginApi::IYPluginApi
   {
   public:
      //-----------------------------------------------------
      ///\brief                                    Constructor
      /// \param [in]   pluginInformation          the plugin information (name, description, version, author...)
      /// \param [in]   instanceData               the instance data
      /// \param [in]   dataPath                   the instance data path
      /// \param [in]   instanceStateHandler       the instance state handler
      /// \param [in]   dataProvider               the database accessor
      /// \param [in]   deviceManager              the device manager
      /// \param [in]   keywordDataAccessLayer     the database keyword access layer
      /// \param [in]   acquisitionHistorizer      the acquisition historizer
      /// \param [in]   location           the location provider
      /// \param [in]   yadomsVersion              the Yadoms version
      //-----------------------------------------------------
      CYPluginApiImplementation(const boost::shared_ptr<const shared::plugin::information::IInformation>& pluginInformation,
                                const boost::shared_ptr<const database::entities::CPlugin>& instanceData,
                                boost::filesystem::path dataPath,
                                const boost::shared_ptr<IInstanceStateHandler>& instanceStateHandler,
                                const boost::shared_ptr<database::IDataProvider>& dataProvider,
                                const boost::shared_ptr<dataAccessLayer::IDeviceManager>& deviceManager,
                                const boost::shared_ptr<dataAccessLayer::IKeywordManager>& keywordDataAccessLayer,
                                const boost::shared_ptr<dataAccessLayer::IAcquisitionHistorizer>& acquisitionHistorizer,
                                const boost::shared_ptr<const shared::ILocation>& location,
                                const shared::versioning::CSemVer& yadomsVersion);

      CYPluginApiImplementation(const CYPluginApiImplementation&) = delete;
      CYPluginApiImplementation(CYPluginApiImplementation&&) = delete;
      CYPluginApiImplementation& operator=(const CYPluginApiImplementation&) = delete;
      CYPluginApiImplementation& operator=(CYPluginApiImplementation&&) = delete;

      ~CYPluginApiImplementation() override = default;

      // IYPluginApi implementation
      void setPluginState(const shared::plugin::yPluginApi::historization::EPluginState& state,
                          const std::string& customMessageId = std::string(),
                          const std::map<std::string, std::string>& customMessageDataParams = std::map<
                             std::string, std::string>()) override;
      void declareDevice(const std::string& device,
                         const std::string& type,
                         const std::string& model,
                         boost::shared_ptr<const shared::plugin::yPluginApi::historization::IHistorizable> keyword,
                         boost::shared_ptr<shared::CDataContainer> details = shared::CDataContainer::make()) override;
      void declareDevice(const std::string& device,
                         const std::string& type,
                         const std::string& model,
                         const std::vector<boost::shared_ptr<const shared::plugin::yPluginApi::historization::
                            IHistorizable>>& keywords,
                         boost::shared_ptr<shared::CDataContainer> details = shared::CDataContainer::make()) override;
      std::vector<std::string> getAllDevices() const override;
      bool deviceExists(const std::string& device) const override;
      boost::shared_ptr<shared::CDataContainer> getDeviceConfiguration(const std::string& device) const override;
      void updateDeviceConfiguration(const std::string& device,
                                     boost::shared_ptr<shared::CDataContainer> configuration) const override;
      boost::shared_ptr<shared::CDataContainer> getDeviceDetails(const std::string& device) const override;
      void updateDeviceDetails(const std::string& device,
                               boost::shared_ptr<shared::CDataContainer> details) const override;
      std::string getDeviceModel(const std::string& device) const override;
      void updateDeviceModel(const std::string& device,
                             const std::string& model) const override;
      std::string getDeviceType(const std::string& device) const override;
      void updateDeviceType(const std::string& device,
                            const std::string& type) const override;
      void updateDeviceState(const std::string& device,
                             const shared::plugin::yPluginApi::historization::EDeviceState& state,
                             const std::string& customMessageId = std::string(),
                             const std::map<std::string, std::string>& customMessageDataParams = std::map<
                                std::string, std::string>()) const override;
      void removeDevice(const std::string& device) override;
      void declareKeyword(const std::string& device,
                          boost::shared_ptr<const shared::plugin::yPluginApi::historization::IHistorizable> keyword,
                          boost::shared_ptr<shared::CDataContainer> details = shared::CDataContainer::make()) override;
      void declareKeywords(const std::string& device,
                           const std::vector<boost::shared_ptr<const shared::plugin::yPluginApi::historization::
                              IHistorizable>>& keywords) override;
      bool keywordExists(const std::string& device,
                         const std::string& keyword) const override;
      bool keywordExists(const std::string& device,
                         boost::shared_ptr<const shared::plugin::yPluginApi::historization::IHistorizable> keyword)
      const override;
      std::vector<std::string> getAllKeywords(const std::string& device) const override;
      void removeKeyword(const std::string& device,
                         const std::string& keyword) override;
      std::string getRecipientValue(int recipientId,
                                    const std::string& fieldName) const override;
      std::vector<int> findRecipientsFromField(const std::string& fieldName,
                                               const std::string& expectedFieldValue) const override;
      bool recipientFieldExists(const std::string& fieldName) const override;
      void historizeData(const std::string& device,
                         boost::shared_ptr<const shared::plugin::yPluginApi::historization::IHistorizable> data)
      override;
      void historizeData(const std::string& device,
                         const std::vector<boost::shared_ptr<const shared::plugin::yPluginApi::historization::
                            IHistorizable>>& dataVect) override;
      boost::shared_ptr<const shared::plugin::information::IInformation> getInformation() const override;
      boost::shared_ptr<shared::CDataContainer> getConfiguration() override;
      const boost::filesystem::path& getDataPath() const override;
      shared::event::CEventHandler& getEventHandler() override;
      boost::shared_ptr<const shared::plugin::information::IYadomsInformation> getYadomsInformation() const override;
      // [END] IYPluginApi implementation 

      int getPluginId() const;

   private:
      //--------------------------------------------------------------
      /// \brief			Plugin information
      //--------------------------------------------------------------
      boost::shared_ptr<const shared::plugin::information::IInformation> _information;

      //--------------------------------------------------------------
      /// \brief			The instance data path
      //--------------------------------------------------------------
      const boost::filesystem::path _dataPath;

      //--------------------------------------------------------------
      /// \brief			The database accessor
      //--------------------------------------------------------------
      const boost::shared_ptr<const database::entities::CPlugin> _instanceData;

      //--------------------------------------------------------------
      /// \brief			The instance state handler
      //--------------------------------------------------------------
      boost::shared_ptr<IInstanceStateHandler> _instanceStateHandler;

      //--------------------------------------------------------------
      /// \brief			The device requester
      //--------------------------------------------------------------
      boost::shared_ptr<dataAccessLayer::IDeviceManager> _deviceManager;

      //--------------------------------------------------------------
      /// \brief			The keyword requester
      //--------------------------------------------------------------
      boost::shared_ptr<dataAccessLayer::IKeywordManager> _keywordDataAccessLayer;

      //--------------------------------------------------------------
      /// \brief			The recipient requester
      //--------------------------------------------------------------
      boost::shared_ptr<database::IRecipientRequester> _recipientRequester;

      //--------------------------------------------------------------
      /// \brief			The Acquisition historizer
      //--------------------------------------------------------------
      boost::shared_ptr<dataAccessLayer::IAcquisitionHistorizer> _acquisitionHistorizer;

      //--------------------------------------------------------------
      /// \brief			The location provider
      //--------------------------------------------------------------
      const boost::shared_ptr<const shared::ILocation> _location;

      //--------------------------------------------------------------
      /// \brief			The Yadoms version
      //--------------------------------------------------------------
      const shared::versioning::CSemVer _yadomsVersion;
   };
} // namespace pluginSystem	
