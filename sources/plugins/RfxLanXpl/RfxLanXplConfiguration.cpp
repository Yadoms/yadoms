#include "stdafx.h"
#include "RfxLanXplConfiguration.h"
#include <algorithm>
#include <shared/Log.h>


void CRfxLanXplConfiguration::initializeWith(const boost::shared_ptr<shared::CDataContainer>& configuration)
{
   m_contener.initializeWith(configuration);
}

bool CRfxLanXplConfiguration::getStartXplhub() const
{
   return m_contener.get<bool>("XplHub");
}

shared::CNetworkInterface CRfxLanXplConfiguration::getXplNetworkInterface() const
{
   const auto interfaces = shared::CNetworkHelper::getNetworkInterfaces();
   try
   {
      const auto interfaceName = m_contener.get<std::string>("networkInterface");
      const auto selectedInterface = std::find_if(interfaces.begin(), interfaces.end(),
                                                  [&interfaceName](const auto& networkInterface)
                                                  {
                                                     return networkInterface.name == interfaceName && networkInterface.address.is_v4();
                                                  });
      if (selectedInterface != interfaces.end())
         return *selectedInterface;
      YADOMS_LOG(error) << "Network interface not found: " << interfaceName;
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Fail to get hub local IP: " << exception.what();
   }

   const auto nonLoopbackInterface = std::find_if(interfaces.begin(), interfaces.end(),
                                                  [](const auto& networkInterface)
                                                  {
                                                     return networkInterface.address.is_v4() && !networkInterface.address.is_loopback();
                                                  });
   if (nonLoopbackInterface != interfaces.end())
      return *nonLoopbackInterface;
   const auto ipv4Interface = std::find_if(interfaces.begin(), interfaces.end(),
                                           [](const auto& networkInterface)
                                           {
                                              return networkInterface.address.is_v4();
                                           });
   if (ipv4Interface != interfaces.end())
      return *ipv4Interface;

   return {};
}
