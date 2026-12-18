#include "stdafx.h"
#include "System.h"

#include <regex>

#include "tools/OperatingSystem.h"
#include <shared/currentTime/Provider.h>
#include <shared/NetworkHelper.h>
#include <shared/ServiceLocator.h>
#include <shared/plugin/yPluginApi/StandardCapacities.h>
#include <startupOptions/IStartupOptions.h>

#include <utility>

#include "RestEndPoint.h"
#include "dateTime/TimeZoneDatabase.h"
#include "web/rest/ErrorAnswer.h"
#include "web/rest/Helpers.h"
#include "web/rest/NoContentAnswer.h"
#include "web/rest/SuccessAnswer.h"

using namespace web::rest::service;

CSystem::CSystem(boost::shared_ptr<dateTime::CTimeZoneDatabase> timezoneDatabase,
                 boost::shared_ptr<hardware::usb::IDevicesLister> usbDevicesLister,
                 boost::shared_ptr<database::IDatabaseRequester> databaseRequester,
                 boost::shared_ptr<dataAccessLayer::IConfigurationManager> configurationManager)
   : _databaseRequester(std::move(databaseRequester)),
     _runningInformation(shared::CServiceLocator::instance().get<IRunningInformation>()),
     _configurationManager(std::move(configurationManager)),
     _timezoneDatabase(std::move(timezoneDatabase)),
     _usbDevicesLister(std::move(usbDevicesLister))
{
}


std::shared_ptr<std::vector<shared::plugin::yPluginApi::CStandardCapacity>> CSystem::getVirtualDevicesSupportedCapacitiesV2()
{
   if (_virtualDevicesSupportedCapacitiesV2)
      return _virtualDevicesSupportedCapacitiesV2;

   _virtualDevicesSupportedCapacitiesV2 = std::make_shared<std::vector<shared::plugin::yPluginApi::CStandardCapacity>>();

   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::ApparentPower());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::ArmingAlarm());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::BatteryLevel());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::CameraMove());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::ColorRGB());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::ColorRGBW());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Counter());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Current());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Curtain());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Dimmable());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Direction());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Distance());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Duration());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Energy());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Event());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Frequency());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Humidity());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Illumination());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Load());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Power());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::PowerFactor());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Pressure());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Rain());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::RainRate());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Rssi());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Speed());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Switch());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Temperature());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Text());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::UpDownStop());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Uv());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Voltage());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Volume());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::WeatherCondition());
   _virtualDevicesSupportedCapacitiesV2->push_back(shared::plugin::yPluginApi::CStandardCapacities::Weight());

   return _virtualDevicesSupportedCapacitiesV2;
}


boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> CSystem::endPoints()
{
   if (_endPoints != nullptr)
      return _endPoints;

   _endPoints = boost::make_shared<std::vector<boost::shared_ptr<IRestEndPoint>>>();
   _endPoints->push_back(MAKE_ENDPOINT(kGet, RestKeyword + "/information", getSystemInformationV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, RestKeyword + "/current-time", getCurrentTimeV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, RestKeyword + "/supported-timezones", getSupportedTimezonesV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, RestKeyword + "/virtual-devices-supported-capacities",
                                       getVirtualDevicesSupportedCapacitiesV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, RestKeyword + "/virtual-devices-supported-capacities/{capacity}",
                                       getVirtualDevicesSupportedCapacitiesV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, RestKeyword + "/serial-ports", getSerialPortsV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, RestKeyword + "/usb-devices", getUsbDevicesV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, RestKeyword + "/network-interfaces", getNetworkInterfacesV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, RestKeyword + "/binding", getBindingV2));

   return _endPoints;
}

boost::shared_ptr<web::rest::IAnswer> CSystem::getSystemInformationV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      const auto fields = request->queryParamAsList("prop");

      shared::CDataContainer result;
      if (fields->empty() || fields->find("platform") != fields->end())
         result.set("platform", _runningInformation->getOperatingSystemName());
      if (fields->empty() || fields->find("platformFamily") != fields->end())
         result.set("platformFamily", tools::COperatingSystem::getName());
      if (fields->empty() || fields->find("yadomsVersion") != fields->end())
         result.set("yadomsVersion", _runningInformation->getSoftwareVersion().getVersion().toString());
      if (fields->empty() || fields->find("startupTime") != fields->end())
         result.set("startupTime", _runningInformation->getStartupDateTime());
      if (fields->empty() || fields->find("executablePath") != fields->end())
         result.set("executablePath", _runningInformation->getExecutablePath());
      if (fields->empty() || fields->find("serverReady") != fields->end())
         result.set("serverReady", _runningInformation->isServerFullyLoaded());
      if (fields->empty() || fields->find("database") != fields->end())
      {
         result.set("database.version", _configurationManager->getDatabaseVersion());
         result.set("database.size", _databaseRequester->getInformation()->get<unsigned int>("size"));
      }
      if (fields->empty() || fields->find("databaseEngine") != fields->end())
      {
         const auto databaseEngine = _databaseRequester->getInformation();
         databaseEngine->remove("size"); // Size is about database, not database-engine
         result.set("databaseEngine", databaseEngine);
      }
      if (fields->empty() || fields->find("backupSupported") != fields->end())
         result.set("backupSupported", _databaseRequester->backupSupported());
      if (fields->empty() || fields->find("developerMode") != fields->end())
         result.set("developerMode", shared::CServiceLocator::instance().get<const startupOptions::IStartupOptions>()->getDeveloperMode());

      if (result.empty())
         return boost::make_shared<CNoContentAnswer>();

      return boost::make_shared<CSuccessAnswer>(result);
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kNotFound,
                                              "Fail to get server configuration");
   }
}

boost::shared_ptr<web::rest::IAnswer> CSystem::getCurrentTimeV2(const boost::shared_ptr<IRequest>& request)
{
   try
   {
      shared::CDataContainer container;
      container.set("now", shared::currentTime::Provider().now());
      return boost::make_shared<CSuccessAnswer>(container);
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get server current time");
   }
}

boost::shared_ptr<web::rest::IAnswer> CSystem::getSupportedTimezonesV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      const auto supportedTimezones = CHelpers::getSupportedTimezonesV2(*request->queryParamAsList("filter"),
                                                                        _timezoneDatabase);

      if (supportedTimezones->empty())
         return boost::make_shared<CNoContentAnswer>();

      shared::CDataContainer container;
      container.set("supportedTimezones", supportedTimezones);
      return boost::make_shared<CSuccessAnswer>(container);
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get supported timezones");
   }
}

boost::shared_ptr<web::rest::IAnswer> CSystem::getVirtualDevicesSupportedCapacitiesV2(const boost::shared_ptr<IRequest>& request)
{
   try
   {
      // Capacity
      const auto capacityFilter = request->pathVariable("capacity", std::string());

      // Filtering
      std::vector<shared::plugin::yPluginApi::CStandardCapacity> capacities;
      if (capacityFilter.empty())
      {
         capacities = *getVirtualDevicesSupportedCapacitiesV2();
      }
      else
      {
         const auto tempCapacities = *getVirtualDevicesSupportedCapacitiesV2();
         const auto foundCapacity = std::find_if(tempCapacities.begin(),
                                                 tempCapacities.end(),
                                                 [&capacityFilter](const auto& capacity)
                                                 {
                                                    return capacityFilter == capacity.getName();
                                                 });
         if (foundCapacity == tempCapacities.end())
            return boost::make_shared<CNoContentAnswer>();

         capacities.push_back(*foundCapacity);
      }

      // Get requested props
      const auto props = request->queryParamAsList("prop");
      std::vector<boost::shared_ptr<shared::CDataContainer>> capacityEntries;
      for (const auto& capacity : capacities)
      {
         auto capacityEntry = boost::make_shared<shared::CDataContainer>();
         if (props->empty() || props->find("name") != props->end())
            capacityEntry->set("name", capacity.getName());
         if (props->empty() || props->find("unit") != props->end())
            capacityEntry->set("unit", capacity.getUnit());
         if (props->empty() || props->find("type") != props->end())
            capacityEntry->set("type", capacity.getType());

         capacityEntries.push_back(capacityEntry);
      }

      shared::CDataContainer container;
      container.set("capacities", capacityEntries);
      return boost::make_shared<CSuccessAnswer>(container);
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get server current time");
   }
}

boost::shared_ptr<web::rest::IAnswer> CSystem::getSerialPortsV2(const boost::shared_ptr<IRequest>& request)
{
   try
   {
      YADOMS_LOG(debug) << "List serial ports...";

      const auto result = CHelpers::getSerialPortsV2();

      if (result->empty())
         return boost::make_shared<CNoContentAnswer>();

      shared::CDataContainer container;
      container.set("serial-ports", result);
      return boost::make_shared<CSuccessAnswer>(container);
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get serial ports");
   }
}

std::vector<std::pair<int, int>> CSystem::toPairsVector(const std::unique_ptr<std::set<std::string>>& vidPidList)
{
   std::vector<std::pair<int, int>> vidPidVector;

   for (const auto& vidPid : *vidPidList)
   {
      const std::regex pattern(R"(\[([0-9]*)\-([0-9]*)\])");
      std::smatch match;

      if (!std::regex_match(vidPid, match, pattern))
      {
         YADOMS_LOG(warning) << "vidPid value wrong format " << vidPid << ", ignored";
         continue;
      }

      vidPidVector.emplace_back(std::stoul(match[1]),
                                std::stoul(match[2]));
   }

   return vidPidVector;
}

boost::shared_ptr<web::rest::IAnswer> CSystem::getUsbDevicesV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      const auto vidPidFilter = request->queryParamAsList("vid-pid");

      const auto foundDevices = CHelpers::getUsbDevicesV2(
         vidPidFilter->empty() ? std::vector<std::pair<int, int>>() : toPairsVector(vidPidFilter),
         _usbDevicesLister);

      if (foundDevices->empty())
         return boost::make_shared<CNoContentAnswer>();

      shared::CDataContainer container;
      container.set("usbDevices", foundDevices);
      return boost::make_shared<CSuccessAnswer>(container);
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get USB devices");
   }
}

boost::shared_ptr<web::rest::IAnswer> CSystem::getNetworkInterfacesV2(const boost::shared_ptr<IRequest>& request)
{
   try
   {
      const auto includeLoopback = request->queryParamExists("withLoopback");

      const auto result = CHelpers::getNetworkInterfacesV2(includeLoopback);

      if (result->empty())
         return boost::make_shared<CNoContentAnswer>();

      shared::CDataContainer container;
      container.set("networkInterfaces", result);
      return boost::make_shared<CSuccessAnswer>(container);
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get network interfaces");
   }
}

boost::shared_ptr<web::rest::IAnswer> CSystem::getBindingV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // Get requested props
      const auto queries = request->queryParamAsList("queries");

      shared::CDataContainer result;

      if (queries->empty() || queries->find("serialPorts") != queries->end())
         result.set("serialPorts", CHelpers::getSerialPortsV2());
      if (queries->empty() || queries->find("usbDevices") != queries->end())
         result.set("usbDevices", CHelpers::getUsbDevicesV2(std::vector<std::pair<int, int>>(),
                                                            _usbDevicesLister));
      if (queries->empty() || queries->find("networkInterfaces") != queries->end())
         result.set("networkInterfaces", CHelpers::getNetworkInterfacesV2(false));
      if (queries->empty() || queries->find("networkInterfacesWithoutLoopback") != queries->end())
         result.set("networkInterfacesWithoutLoopback", CHelpers::getNetworkInterfacesV2(true));
      if (queries->empty() || queries->find("platformIsWindows") != queries->end())
         result.set("platformIsWindows", tools::COperatingSystem::getName() == "windows");
      if (queries->empty() || queries->find("platformIsLinux") != queries->end())
         result.set("platformIsLinux", tools::COperatingSystem::getName() == "linux");
      if (queries->empty() || queries->find("platformIsMac") != queries->end())
         result.set("platformIsMac", tools::COperatingSystem::getName() == "mac");
      if (queries->empty() || queries->find("supportedTimezones") != queries->end())
         result.set("supportedTimezones", CHelpers::getSupportedTimezonesV2(std::set<std::string>(),
                                                                            _timezoneDatabase));

      return boost::make_shared<CSuccessAnswer>(result);
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get binding queries");
   }
}
