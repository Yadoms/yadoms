#pragma once

#include "IRestService.h"
#include "database/IDataProvider.h"

namespace web::rest::service
{
   class CAcquisition final : public IRestService
   {
   public:
      explicit CAcquisition(boost::shared_ptr<database::IDataProvider> dataProvider);

      CAcquisition(const CAcquisition&) = delete;
      CAcquisition(CAcquisition&&) = delete;
      CAcquisition& operator=(const CAcquisition&) = delete;
      CAcquisition& operator=(CAcquisition&&) = delete;

      ~CAcquisition() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      boost::shared_ptr<database::IDataProvider> _dataProvider;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;
   };
}
