#include "stdafx.h"
#include "Information.h"
#include "tools/SupportedPlatformsChecker.h"
#include "InvalidPluginException.hpp"
#include "shared/Log.h"

using namespace pluginSystem;

CInformation::CInformation(const boost::filesystem::path& pluginPath)
   : _path(pluginPath),
     _isSupportedOnThisPlatform(true),
     _package(shared::CDataContainer::make())
{
   try
   {
      const auto packageFile = _path / "package.json";
      _package->deserializeFromFile(packageFile.string());
   }
   catch (shared::exception::CException& e)
   {
      throw shared::exception::CInvalidParameter(pluginPath.stem().string() + std::string(" : Error reading package.json : ") + e.what());
   }

   try
   {
      // Get and check data

      _type = _package->get<std::string>("type");
      if (_type.empty())
         throw shared::exception::CInvalidParameter("Error reading package.json : plugin type can not be empty");

      try
      {
         _version = shared::versioning::CSemVer(_package->get<std::string>("version"));
      }
      catch (std::exception&)
      {
         throw shared::exception::CInvalidParameter("Error reading package.json : plugin version doesn't match expected SEMVER format (x.x.x)");
      }

      _author = _package->get<std::string>("author");
      if (_author.empty())
         throw shared::exception::CInvalidParameter("Error reading package.json : plugin author can not be empty");

      if (_package->containsValue("url"))
         _url = _package->get<std::string>("url"); // No check on URL
      else
         _url = std::string();

      if (_package->containsValue("supportedPlatforms") || _package->containsChild("supportedPlatforms"))
         _isSupportedOnThisPlatform =
            tools::CSupportedPlatformsChecker::isSupported(_package->get<shared::CDataContainer>("supportedPlatforms"));
      else
         _isSupportedOnThisPlatform = true;

      if (_package->containsValue("supportManuallyDeviceCreation"))
         _supportManuallyCreatedDevice = _package->get<bool>("supportManuallyDeviceCreation");
      else
         _supportManuallyCreatedDevice = false;

      if (_package->containsValue("supportDeviceRemovedNotification"))
         _supportDeviceRemovedNotification = _package->get<bool>("supportDeviceRemovedNotification");
      else
         _supportDeviceRemovedNotification = false;

      if (_package->containsChild("configurationSchema"))
         _configurationSchema = _package->getChild("configurationSchema");
      else
         _configurationSchema = shared::CDataContainer::EmptyContainerSharedPtr;

      if (_package->containsChild("deviceConfiguration.staticConfigurationSchema"))
         _deviceStaticConfigurationSchema = _package->getChild("deviceConfiguration.staticConfigurationSchema");
      else
         _deviceStaticConfigurationSchema = nullptr;

      if (_package->containsChild("deviceConfiguration.dynamicConfigurationSchema"))
         _deviceDynamicConfigurationSchema = _package->getChild("deviceConfiguration.dynamicConfigurationSchema");
      else
         _deviceDynamicConfigurationSchema = nullptr;
   }
   catch (shared::exception::CException& e)
   {
      // Set plugin as not supported
      _isSupportedOnThisPlatform = false;
      throw shared::exception::CInvalidParameter(
         pluginPath.stem().string() + std::string(" : Error reading package.json : data not found : ") + e.what());
   }

   const auto pluginFolder = _path.filename().string();
   if (!boost::equal(pluginFolder, _type))
   {
      // Set plugin as not supported
      _isSupportedOnThisPlatform = false;
      throw CInvalidPluginException(_type,
                                    std::string("The plugin folder '")
                                    + pluginFolder
                                    + "' does not match plugin type '"
                                    + _type
                                    + "'");
   }
}

const std::string& CInformation::getType() const
{
   return _type;
}

const shared::versioning::CSemVer& CInformation::getVersion() const
{
   return _version;
}


const std::string& CInformation::getAuthor() const
{
   return _author;
}

const std::string& CInformation::getUrl() const
{
   return _url;
}

std::string CInformation::getIdentity() const
{
   std::ostringstream formatedInformations;
   formatedInformations << _type;
   formatedInformations << " v" << _version.toString();
   return formatedInformations.str();
}


std::string CInformation::toString() const
{
   // Full information = identity + author name + url
   std::ostringstream formatedInformation;

   formatedInformation << getIdentity();
   formatedInformation << " by " << _author;
   formatedInformation << " (" << _url << ")";

   return formatedInformation.str();
}

bool CInformation::isSupportedOnThisPlatform() const
{
   return _isSupportedOnThisPlatform;
}

bool CInformation::getSupportManuallyCreatedDevice() const
{
   return _supportManuallyCreatedDevice;
}

bool CInformation::getSupportDeviceRemovedNotification() const
{
   return _supportDeviceRemovedNotification;
}

boost::shared_ptr<const shared::CDataContainer> CInformation::getConfigurationSchema() const
{
   return _configurationSchema;
}

boost::shared_ptr<const shared::CDataContainer> CInformation::getDeviceStaticConfigurationSchema() const
{
   return _deviceStaticConfigurationSchema;
}

boost::shared_ptr<const shared::CDataContainer> CInformation::getDeviceDynamicConfigurationSchema() const
{
   return _deviceDynamicConfigurationSchema;
}

boost::shared_ptr<const shared::CDataContainer> CInformation::getLabels(const std::vector<std::string>& locales) const
{
   if (!locales.empty())
   {
      for (const auto& locale : locales)
      {
         const auto shortLocale = locale.substr(0, 2);
         if (const auto labels = _labelsCache.find(shortLocale);
            labels != _labelsCache.end())
            return labels->second;

         try
         {
            const auto labelFilePath = getPath() / std::string("locales/" + shortLocale + ".json");
            if (!boost::filesystem::exists(labelFilePath))
               continue;

            _labelsCache[shortLocale] = shared::CDataContainer::make(labelFilePath);
            return _labelsCache[shortLocale];
         }
         catch (const std::exception&)
         {
            YADOMS_LOG(warning) << "Failed to load label file for locale: " << shortLocale;
         }
      }
   }

   try
   {
      return shared::CDataContainer::make(getPath() / std::string("locales/en.json"));
   }
   catch (const std::exception&)
   {
      throw std::invalid_argument(
         "Unable to find valid locale file for plugin " + getType() +
         ". Tried requested locales, and 'en' as default");
   }
}

boost::shared_ptr<const shared::CDataContainer> CInformation::getPackage() const
{
   return _package;
}

const boost::filesystem::path& CInformation::getPath() const
{
   return _path;
}
