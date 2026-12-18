#include "stdafx.h"
#include "EventLogger.h"

using namespace web::rest::service;

CEventLogger::CEventLogger(const boost::shared_ptr<dataAccessLayer::IEventLogger>& dataProvider)
   : _dataProvider(dataProvider)
{
}

boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> CEventLogger::endPoints()
{
   if (_endPoints != nullptr)
      return _endPoints;

   _endPoints = boost::make_shared<std::vector<boost::shared_ptr<IRestEndPoint>>>();
   //TODO (lorsque l'EventLogger sera refactoré)

   return _endPoints;
}
