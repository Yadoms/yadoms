//
// NetworkHelper.h
//
// Platforms network helper
//
#pragma once

#include <boost/asio/ip/address.hpp>
#include <string>
#include <vector>

namespace shared
{
   struct CNetworkInterface
   {
      std::string name;
      std::string displayName;
      boost::asio::ip::address address;
   };

   class CNetworkHelper
   {
   public:
      virtual ~CNetworkHelper();

      static std::vector<CNetworkInterface> getNetworkInterfaces();
      static std::vector<boost::asio::ip::address> getLocalIps();

   private:
      //--------------------------------------------------------------
      /// \brief			Constructor
      //--------------------------------------------------------------
      CNetworkHelper();
   };

} // namespace shared