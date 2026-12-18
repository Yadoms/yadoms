#include "stdafx.h"
#include "PluginEventLogger.h"
#include <utility>

using namespace web::rest::service;

CPluginEventLogger::CPluginEventLogger(boost::shared_ptr<database::IDataProvider> dataProvider)
   : _dataProvider(std::move(dataProvider))
{
}

boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> CPluginEventLogger::endPoints()
{
   if (_endPoints != nullptr)
      return _endPoints;

   _endPoints = boost::make_shared<std::vector<boost::shared_ptr<IRestEndPoint>>>();
   //TODO (lorsque l'EventLogger sera refactoré)

   return _endPoints;
}
