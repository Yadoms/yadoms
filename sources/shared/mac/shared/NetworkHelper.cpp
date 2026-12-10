#include "stdafx.h"

#include "../../shared/exception/Exception.hpp"
#include "../../shared/Log.h"
#include "NetworkHelper.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <ifaddrs.h>

namespace shared
{

CNetworkHelper::CNetworkHelper()
{
}

CNetworkHelper::~CNetworkHelper()
{
}

std::vector<CNetworkInterface> CNetworkHelper::getNetworkInterfaces()
{
   struct ifaddrs* rawInterfaces = nullptr;
   if (getifaddrs(&rawInterfaces) != 0)
      throw exception::CException("Unable to list local network interfaces");

   const std::unique_ptr<ifaddrs, decltype(&freeifaddrs)> interfaces(rawInterfaces, &freeifaddrs);
   std::vector<CNetworkInterface> result;
   for (auto* interface = interfaces.get(); interface; interface = interface->ifa_next)
   {
      if (!interface->ifa_addr || !(interface->ifa_flags & IFF_UP))
         continue;

      char addressBuffer[INET6_ADDRSTRLEN] = {};
      const auto family = interface->ifa_addr->sa_family;
      const void* address = nullptr;
      if (family == AF_INET)
         address = &reinterpret_cast<const sockaddr_in*>(interface->ifa_addr)->sin_addr;
      else if (family == AF_INET6)
         address = &reinterpret_cast<const sockaddr_in6*>(interface->ifa_addr)->sin6_addr;
      else
         continue;

      if (!inet_ntop(family, address, addressBuffer, sizeof(addressBuffer)))
         throw exception::CException("Unable to format network interface address");

      boost::system::error_code error;
      auto parsedAddress = boost::asio::ip::make_address(addressBuffer, error);
      if (error)
         throw exception::CException("Unable to parse network interface address " + std::string(addressBuffer) + ": " + error.message());
      if (family == AF_INET6)
      {
         auto addressV6 = parsedAddress.to_v6();
         addressV6.scope_id(reinterpret_cast<const sockaddr_in6*>(interface->ifa_addr)->sin6_scope_id);
         parsedAddress = addressV6;
      }

      result.push_back({interface->ifa_name, interface->ifa_name, parsedAddress});
   }
   return result;
}

std::vector<boost::asio::ip::address> CNetworkHelper::getLocalIps()
{
   std::vector<boost::asio::ip::address> result;
   for (const auto& interface : getNetworkInterfaces())
   {
      if (interface.address.is_v4())
         result.push_back(interface.address);
   }
   return result;
}

} // namespace shared