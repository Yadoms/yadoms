#include "stdafx.h"

#include "../../shared/exception/Exception.hpp"
#include "NetworkHelper.h"
#include <algorithm>
#include <iphlpapi.h>
#include <memory>
#include <winsock2.h>
#include <ws2tcpip.h>

namespace shared
{
   CNetworkHelper::CNetworkHelper() = default;
   CNetworkHelper::~CNetworkHelper() = default;

   namespace
   {
      std::string toUtf8(const wchar_t* value)
      {
         if (!value || !*value)
            return {};

         const auto requiredSize = WideCharToMultiByte(CP_UTF8, 0, value, -1, nullptr, 0, nullptr, nullptr);
         if (requiredSize <= 1)
            throw exception::CException("Unable to convert network interface name to UTF-8");

         std::string result(static_cast<size_t>(requiredSize), '\0');
         if (WideCharToMultiByte(CP_UTF8, 0, value, -1, result.data(), requiredSize, nullptr, nullptr) == 0)
            throw exception::CException("Unable to convert network interface name to UTF-8");
         result.resize(static_cast<size_t>(requiredSize - 1));
         return result;
      }
   }

   std::vector<CNetworkInterface> CNetworkHelper::getNetworkInterfaces()
   {
      ULONG bufferSize = 0;
      auto status = GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_PREFIX, nullptr, nullptr, &bufferSize);
      if (status == ERROR_NO_DATA)
         return {};
      if (status != ERROR_BUFFER_OVERFLOW)
         throw exception::CException("Unable to determine network interface list size: " + std::to_string(status));

      std::vector<unsigned char> buffer(bufferSize);
      auto* adapters = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.data());
      status = GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_PREFIX, nullptr, adapters, &bufferSize);
      if (status != NO_ERROR)
         throw exception::CException("Unable to list network interfaces: " + std::to_string(status));

      std::vector<CNetworkInterface> result;
      for (auto* adapter = adapters; adapter; adapter = adapter->Next)
      {
         if (adapter->OperStatus != IfOperStatusUp)
            continue;

         const auto name = adapter->AdapterName ? adapter->AdapterName : "";
         const auto displayName = toUtf8(adapter->FriendlyName);
         for (auto* address = adapter->FirstUnicastAddress; address; address = address->Next)
         {
            const auto* socketAddress = address->Address.lpSockaddr;
            if (!socketAddress)
               continue;

            boost::asio::ip::address ip;
            if (socketAddress->sa_family == AF_INET)
            {
               const auto* ipv4 = reinterpret_cast<const sockaddr_in*>(socketAddress);
               ip = boost::asio::ip::address_v4(ntohl(ipv4->sin_addr.s_addr));
            }
            else if (socketAddress->sa_family == AF_INET6)
            {
               const auto* ipv6 = reinterpret_cast<const sockaddr_in6*>(socketAddress);
               boost::asio::ip::address_v6::bytes_type bytes;
               std::copy_n(ipv6->sin6_addr.u.Byte, bytes.size(), bytes.begin());
               ip = boost::asio::ip::address_v6(bytes, ipv6->sin6_scope_id);
            }
            else
            {
               continue;
            }

            result.push_back({name, displayName, ip});
         }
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
