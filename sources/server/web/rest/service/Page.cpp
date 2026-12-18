#include "stdafx.h"
#include "Page.h"
#include <utility>

using namespace web::rest::service;

CPage::CPage(boost::shared_ptr<database::IDataProvider> dataProvider)
   : _dataProvider(std::move(dataProvider))
{
}

boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> CPage::endPoints()
{
   if (_endPoints != nullptr)
      return _endPoints;

   _endPoints = boost::make_shared<std::vector<boost::shared_ptr<IRestEndPoint>>>();

   return _endPoints;
}
