#pragma once

#include "IRestService.h"
#include "database/IDataProvider.h"

namespace web::rest::service
{
   class CPage final : public IRestService
   {
   public:
      explicit CPage(boost::shared_ptr<database::IDataProvider> dataProvider);

      CPage(const CPage&) = delete;
      CPage(CPage&&) = delete;
      CPage& operator=(const CPage&) = delete;
      CPage& operator=(CPage&&) = delete;

      ~CPage() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      boost::shared_ptr<database::IDataProvider> _dataProvider;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;
   };
}
