#include "stdafx.h"
#include "Acquisition.h"
#include <utility>

using namespace web::rest::service;

CAcquisition::CAcquisition(boost::shared_ptr<database::IDataProvider> dataProvider)
   : _dataProvider(std::move(dataProvider))
{
}

boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> CAcquisition::endPoints()
{
   if (_endPoints != nullptr)
      return _endPoints;

   // No end point for this service
   _endPoints = boost::make_shared<std::vector<boost::shared_ptr<IRestEndPoint>>>();

   return _endPoints;
}
