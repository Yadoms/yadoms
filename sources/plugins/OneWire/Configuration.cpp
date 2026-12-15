#include "stdafx.h"
#include "Configuration.h"
#include <shared/plugin/yPluginApi/YPluginConfiguration.hpp>
#include <shared/Log.h>

// Shortcut to yPluginApi namespace
namespace yApi = shared::plugin::yPluginApi;

CConfiguration::CConfiguration()
   :m_isOwfsMode(false),
   m_isKernelMode(false)
{
}

CConfiguration::~CConfiguration()
{
}

void CConfiguration::initializeWith(const boost::shared_ptr<shared::CDataContainer> &data)
{
   yApi::YPluginConfiguration configurationData;
   configurationData.initializeWith(data);

   try
   {
      if (configurationData.exists("linuxMode"))
      {
         m_isOwfsMode = configurationData.get<bool>("linuxMode.content.owfs.radio");
         if (m_isOwfsMode)
            m_owfsMountPoint = std::filesystem::path(configurationData.get<std::string>("linuxMode.content.owfs.content.mountPoint"));

         m_isKernelMode = configurationData.get<bool>("linuxMode.content.kernel.radio");
         if (m_isKernelMode)
            m_kernelMountPoint = std::filesystem::path(configurationData.get<std::string>("linuxMode.content.kernel.content.mountPoint"));
      }
   }
   catch (const shared::exception::CException& e)
   {
      YADOMS_LOG(error) << "OneWire configuration could not be loaded, " << e.what();
   }
}

bool CConfiguration::isOwfsMode() const
{
   return m_isOwfsMode;
}

bool CConfiguration::isKernelMode() const
{
   return m_isKernelMode;
}

const std::filesystem::path& CConfiguration::getOwfsMountPoint() const
{
   return m_owfsMountPoint;
}

const std::filesystem::path& CConfiguration::getKernelMountPoint() const
{
   return m_kernelMountPoint;
}
