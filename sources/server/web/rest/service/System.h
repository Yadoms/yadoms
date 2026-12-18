#pragma once
#include "IRestService.h"
#include "hardware/usb/IDevicesLister.h"
#include "IRunningInformation.h"
#include <shared/plugin/yPluginApi/StandardCapacity.h>

#include "dataAccessLayer/IConfigurationManager.h"
#include "database/IDatabaseRequester.h"
#include "dateTime/TimeZoneDatabase.h"
#include "shared/plugin/yPluginApi/MeasureType.h"

namespace web::rest::service
{
   class CSystem final : public IRestService
   {
   public:
      explicit CSystem(boost::shared_ptr<dateTime::CTimeZoneDatabase> timezoneDatabase,
                       boost::shared_ptr<hardware::usb::IDevicesLister> usbDevicesLister,
                       boost::shared_ptr<database::IDatabaseRequester> databaseRequester,
                       boost::shared_ptr<dataAccessLayer::IConfigurationManager> configurationManager);

      CSystem(const CSystem&) = delete;
      CSystem(CSystem&&) = delete;
      CSystem& operator=(const CSystem&) = delete;
      CSystem& operator=(CSystem&&) = delete;

      ~CSystem() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      boost::shared_ptr<IAnswer> getSystemInformationV2(const boost::shared_ptr<IRequest>& request) const;
      static boost::shared_ptr<IAnswer> getCurrentTimeV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> getSupportedTimezonesV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getVirtualDevicesSupportedCapacitiesV2(const boost::shared_ptr<IRequest>& request);
      static boost::shared_ptr<IAnswer> getSerialPortsV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> getUsbDevicesV2(const boost::shared_ptr<IRequest>& request) const;
      static boost::shared_ptr<IAnswer> getNetworkInterfacesV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> getBindingV2(const boost::shared_ptr<IRequest>& request) const;

      static std::vector<std::pair<int, int>> toPairsVector(const std::unique_ptr<std::set<std::string>>& vidPidList);
      std::shared_ptr<std::vector<shared::plugin::yPluginApi::CStandardCapacity>> getVirtualDevicesSupportedCapacitiesV2();

      inline static const std::string RestKeyword = "system";  // NOLINT(bugprone-throwing-static-initialization)

      boost::shared_ptr<database::IDatabaseRequester> _databaseRequester;
      boost::shared_ptr<IRunningInformation> _runningInformation;
      boost::shared_ptr<dataAccessLayer::IConfigurationManager> _configurationManager;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;

      std::shared_ptr<std::vector<shared::plugin::yPluginApi::CStandardCapacity>> _virtualDevicesSupportedCapacitiesV2;

      boost::shared_ptr<dateTime::CTimeZoneDatabase> _timezoneDatabase;
      boost::shared_ptr<hardware::usb::IDevicesLister> _usbDevicesLister;
   };
}
