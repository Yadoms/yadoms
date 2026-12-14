#include "stdafx.h"
#include "urlManager.h"
#include "http/HttpMethods.h"

boost::shared_ptr<shared::CDataContainer> urlManager::sendCommand(const std::string& socket, boost::shared_ptr<shared::CDataContainer> parameters)
{
   std::stringstream url;

   // create the URL
   url << "http://" << socket << "/api/xdevices.json";

   return http::CHttpMethods::SendGetRequest(url.str(), parameters);
}