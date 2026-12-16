#pragma once
#include <vector>
#include "IRestEndPoint.h"

namespace web::rest::service
{
   //----------------------------
   ///\brief   Interface for REST service
   //----------------------------
   class IRestService
   {
   public:
      virtual ~IRestService() = default;

      IRestService() = default;
      IRestService(const IRestService&) = delete;
      IRestService(IRestService&&) = delete;
      IRestService& operator=(const IRestService&) = delete;
      IRestService& operator=(IRestService&&) = delete;

      //--------------------------------------   
      ///\brief   List all end-points of the service
      //-------------------------------------- 
      virtual boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() = 0;
   };
}
