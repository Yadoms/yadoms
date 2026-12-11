#pragma once

#include <shared/plugin/information/IInformation.h>
#include <shared/DataContainer.h>

namespace pluginSystem
{
   //--------------------------------------------------------------
   /// \brief		Container class for plugin information
   //--------------------------------------------------------------
   class CInformation final : public shared::plugin::information::IInformation
   {
   public:
      //--------------------------------------------------------------
      /// \brief	      Constructor
      /// \param[in]    pluginPath : plugin path
      /// \throw        exception::CInvalidParameter if file is not valid or complete
      //--------------------------------------------------------------
      explicit CInformation(const boost::filesystem::path& pluginPath);

      CInformation(const CInformation&) = delete;
      CInformation(CInformation&&) = delete;
      CInformation& operator=(const CInformation&) = delete;
      CInformation& operator=(CInformation&&) = delete;

      ~CInformation() override = default;

      // shared::plugin::IInformation implementation
      const std::string& getType() const override;
      const shared::versioning::CSemVer& getVersion() const override;
      const std::string& getAuthor() const override;
      const std::string& getUrl() const override;
      std::string getIdentity() const override;
      std::string toString() const override;
      bool isSupportedOnThisPlatform() const override;
      bool getSupportManuallyCreatedDevice() const override;
      bool getSupportDeviceRemovedNotification() const override;
      boost::shared_ptr<const shared::CDataContainer> getConfigurationSchema() const override;
      boost::shared_ptr<const shared::CDataContainer> getDeviceStaticConfigurationSchema() const override;
      boost::shared_ptr<const shared::CDataContainer> getDeviceDynamicConfigurationSchema() const override;
      boost::shared_ptr<const shared::CDataContainer> getLabels(const std::vector<std::string>& locales) const override;
      boost::shared_ptr<const shared::CDataContainer> getPackage() const override;
      const boost::filesystem::path& getPath() const override;
      // [END] shared::plugin::IInformation implementation

   private:
      std::string _type;
      shared::versioning::CSemVer _version;
      std::string _author;
      std::string _url;
      const boost::filesystem::path _path;
      bool _supportManuallyCreatedDevice;
      bool _supportDeviceRemovedNotification;
      bool _isSupportedOnThisPlatform;
      boost::shared_ptr<shared::CDataContainer> _configurationSchema;
      boost::shared_ptr<shared::CDataContainer> _deviceStaticConfigurationSchema;
      boost::shared_ptr<shared::CDataContainer> _deviceDynamicConfigurationSchema;
      mutable std::map<std::string, boost::shared_ptr<const shared::CDataContainer>> _labelsCache;
      boost::shared_ptr<shared::CDataContainer> _package;
   };
}
