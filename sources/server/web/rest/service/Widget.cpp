#include "stdafx.h"
#include "Widget.h"
#include <fstream>

#include "RestEndPoint.h"
#include "shared/exception/EmptyResult.hpp"
#include "web/rest/CreatedAnswer.h"
#include "web/rest/ErrorAnswer.h"
#include "web/rest/Helpers.h"
#include "web/rest/NoContentAnswer.h"

using namespace web::rest::service;

CWidget::CWidget(const boost::shared_ptr<database::IDataProvider>& dataProvider,
                 std::string webServerPath)
   : _dataProvider(dataProvider)
{
}

boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> CWidget::endPoints()
{
   if (_endPoints != nullptr)
      return _endPoints;

   _endPoints = boost::make_shared<std::vector<boost::shared_ptr<IRestEndPoint>>>();

   _endPoints->push_back(MAKE_ENDPOINT(kGet, "widgets", getWidgetsV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, "widgets/{id}", getWidgetsV2));

   _endPoints->push_back(MAKE_ENDPOINT(kPost, "widgets", createWidgetV2));
   _endPoints->push_back(MAKE_ENDPOINT(kPatch, "widgets/{id}", updateWidgetV2));
   _endPoints->push_back(MAKE_ENDPOINT(kDelete, "widgets/{id}", deleteWidgetV2));

   return _endPoints;
}

boost::shared_ptr<web::rest::IAnswer> CWidget::getWidgetsV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // ID
      const auto widgetId = request->pathVariableExists("id")
                               ? std::make_optional(static_cast<int>(std::stol(request->pathVariable("id"))))
                               : std::optional<int>();

      // Filtering
      const auto page = request->queryParamExists("page")
                           ? std::make_optional(static_cast<int>(std::stol(request->queryParam("page"))))
                           : std::optional<int>();

      // Process the request
      std::vector<boost::shared_ptr<database::entities::CWidget>> widgets;
      if (widgetId)
         widgets.push_back(_dataProvider->getWidgetRequester()->getWidget(*widgetId));
      else if (page)
         widgets = _dataProvider->getWidgetRequester()->getWidgetsForPage(*page);
      else
         widgets = _dataProvider->getWidgetRequester()->getWidgets();

      if (widgets.empty())
         return boost::make_shared<CNoContentAnswer>();

      // Get requested props
      const auto props = request->queryParamAsList("prop");
      std::vector<boost::shared_ptr<shared::CDataContainer>> widgetsEntries;
      for (const auto& widget : widgets)
      {
         auto widgetEntry = boost::make_shared<shared::CDataContainer>();
         if (props->empty() || props->find("id") != props->end())
            widgetEntry->set("id", widget->Id());
         if (props->empty() || props->find("page") != props->end())
            widgetEntry->set("page", widget->IdPage());
         if (props->empty() || props->find("type") != props->end())
            widgetEntry->set("type", widget->Type());
         if (props->empty() || props->find("position") != props->end())
            widgetEntry->set("position", widget->Position());
         if (props->empty() || props->find("title") != props->end())
            widgetEntry->set("title", widget->Title());
         if (props->empty() || props->find("configuration") != props->end())
            widgetEntry->set("configuration", widget->Configuration());

         widgetsEntries.push_back(widgetEntry);
      }

      return CHelpers::formatGetMultiItemsAnswer(widgets.size() == 1,
                                                 widgetsEntries,
                                                 "widgets");
   }
   catch (const shared::exception::CEmptyResult& exception)
   {
      YADOMS_LOG(error) << "Error processing getWidgets request : " << exception.what();
      return boost::make_shared<CNoContentAnswer>();
   }
   catch (const shared::exception::COutOfRange& exception)
   {
      YADOMS_LOG(error) << "Error processing getWidgets request : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest);
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Error processing getWidgets request : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get widgets");
   }
}

boost::shared_ptr<web::rest::IAnswer> CWidget::createWidgetV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      return CHelpers::transactionalMethodV2(
         request,
         _dataProvider,
         [this](const auto& req) -> boost::shared_ptr<IAnswer>
         {
            shared::CDataContainer widgetToCreate(req->body());

            database::entities::CWidget widget;
            widget.fillFromContent(widgetToCreate);
            const auto idCreated = _dataProvider->getWidgetRequester()->addWidget(widget);
            return boost::make_shared<CCreatedAnswer>("widgets/" + std::to_string(idCreated));
         });
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to create plugin instance");
   }
}

boost::shared_ptr<web::rest::IAnswer> CWidget::updateWidgetV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // ID
      const auto id = request->pathVariable("id", std::string());
      if (id.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "widget id was not provided");
      const auto widgetId = static_cast<int>(std::stol(id));

      if (request->body().empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "body was not provided");

      const auto body = shared::CDataContainer::make(request->body());
      if (body->empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "body was not provided");

      try
      {
         _dataProvider->getWidgetRequester()->getWidget(widgetId);
      }
      catch (const shared::exception::CEmptyResult&)
      {
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kNotFound,
                                                 "widget not found");
      }

      // Filter only client-modifiable fields
      database::entities::CWidget widgetToUpdate;
      widgetToUpdate.Id = widgetId;
      if (body->exists("page"))
         widgetToUpdate.IdPage = body->get<int>("page");
      if (body->exists("position"))
         widgetToUpdate.Position = body->get<int>("position");
      if (body->exists("title"))
         widgetToUpdate.Title = body->get<std::string>("title");
      if (body->exists("configuration"))
         widgetToUpdate.Configuration = body->get<boost::shared_ptr<shared::CDataContainer>>("configuration");

      return CHelpers::transactionalMethodV2(
         request,
         _dataProvider,
         [this, &widgetToUpdate](const auto&) -> boost::shared_ptr<IAnswer>
         {
            _dataProvider->getWidgetRequester()->updateWidget(widgetToUpdate, false);
            return boost::make_shared<CNoContentAnswer>();
         });
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Error processing updateWidget request : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to update widget");
   }
}

boost::shared_ptr<web::rest::IAnswer> CWidget::deleteWidgetV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      return CHelpers::transactionalMethodV2(
         request,
         _dataProvider,
         [this](const auto& req) -> boost::shared_ptr<IAnswer>
         {
            // ID
            const auto id = req->pathVariable("id", std::string());
            if (id.empty())
               return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                       "widget id was not provided");
            const auto widgetId = static_cast<int>(std::stol(id));

            try
            {
               _dataProvider->getWidgetRequester()->removeWidget(widgetId);
            }
            catch (const shared::exception::CEmptyResult&)
            {
               return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kNotFound,
                                                       "widget not found");
            }

            return boost::make_shared<CNoContentAnswer>();
         });
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Error processing deleteWidget request : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to delete widget");
   }
}
