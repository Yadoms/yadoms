#include "stdafx.h"
#include "Configuration.h"
#include <shared/exception/EmptyResult.hpp>
#include <utility>
#include "RestEndPoint.h"
#include "web/rest/ErrorAnswer.h"
#include "web/rest/Helpers.h"
#include "web/rest/NoContentAnswer.h"
#include "web/rest/SuccessAnswer.h"

using namespace web::rest::service;

std::string CConfiguration::_restKeyword = std::string("configurations");


CConfiguration::CConfiguration(boost::shared_ptr<database::IDataProvider> dataProvider,
                               boost::shared_ptr<dataAccessLayer::IConfigurationManager> configurationManager)
   : _dataProvider(std::move(dataProvider)),
     _configurationManager(std::move(configurationManager))
{
}

boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> CConfiguration::endPoints()
{
   if (_endPoints != nullptr)
      return _endPoints;

   _endPoints = boost::make_shared<std::vector<boost::shared_ptr<IRestEndPoint>>>();
   _endPoints->push_back(MAKE_ENDPOINT(kGet, _restKeyword + "/server", getServerConfigurationV2));
   _endPoints->push_back(MAKE_ENDPOINT(kPatch, _restKeyword + "/server", updateServerConfigurationV2));
   _endPoints->push_back(MAKE_ENDPOINT(kDelete, _restKeyword + "/server", resetServerConfigurationV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, _restKeyword + "/externals/{section}", getExternalConfigurationV2));
   _endPoints->push_back(MAKE_ENDPOINT(kPut, _restKeyword + "/externals/{section}", saveExternalConfigurationV2));

   return _endPoints;
}

boost::shared_ptr<web::rest::IAnswer> CConfiguration::resetServerConfigurationV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      _configurationManager->resetServerConfiguration();
      return boost::make_shared<CSuccessAnswer>(*_configurationManager->getServerConfiguration());
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kNotFound,
                                              "Fail to reset server configuration");
   }
}

boost::shared_ptr<web::rest::IAnswer> CConfiguration::getServerConfigurationV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      return boost::make_shared<CSuccessAnswer>(*_configurationManager->getServerConfiguration());
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kNotFound,
                                              "Fail to get server configuration");
   }
}

boost::shared_ptr<web::rest::IAnswer> CConfiguration::updateServerConfigurationV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      if (request->contentType() != EContentType::kJson)
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kUnsupportedMediaType);

      return CHelpers::transactionalMethodV2(
         request,
         _dataProvider,
         [this](const auto& req) -> boost::shared_ptr<IAnswer>
         {
            const auto currentConfiguration = _configurationManager->getServerConfiguration();

            shared::CDataContainer newConfiguration(req->body());

            // Protect on overwriting read-only data (removing all read-only data)
            newConfiguration.remove("firstStart");
            newConfiguration.remove("location.status");

            currentConfiguration->mergeFrom(newConfiguration);

            _configurationManager->saveServerConfiguration(*currentConfiguration);
            return boost::make_shared<CNoContentAnswer>();
         });
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to save server configuration");
   }
}

boost::shared_ptr<web::rest::IAnswer> CConfiguration::getExternalConfigurationV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // Section
      const auto section = request->pathVariable("section", std::string());
      if (section.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "External configuration section was not provided");

      return boost::make_shared<CSuccessAnswer>(*_configurationManager->getExternalConfiguration(section));
   }
   catch (const shared::exception::CEmptyResult&)
   {
      return boost::make_shared<CNoContentAnswer>();
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "No external configuration for " + request->queryParam("section") + " section");
   }
}

boost::shared_ptr<web::rest::IAnswer> CConfiguration::saveExternalConfigurationV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // Section
      const auto section = request->pathVariable("section", std::string());
      if (section.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "External configuration section was not provided");

      if (request->contentType() != EContentType::kJson)
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kUnsupportedMediaType);

      _configurationManager->saveExternalConfiguration(section,
                                                       shared::CDataContainer(request->body()));

      return boost::make_shared<CNoContentAnswer>();
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to save external configuration for " + request->queryParam("section") + " section");
   }
}
