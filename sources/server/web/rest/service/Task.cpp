#include "stdafx.h"
#include "Task.h"

#include <regex>
#include <utility>
#include "RestEndPoint.h"
#include "task/IInstance.h"
#include "task/Scheduler.h"
#include "web/poco/RestDispatcherHelpers.hpp"
#include "web/poco/RestResult.h"
#include "web/rest/ErrorAnswer.h"
#include "web/rest/Helpers.h"
#include "web/rest/NoContentAnswer.h"
#include "web/rest/SuccessAnswer.h"

using namespace web::rest::service;

CTask::CTask(boost::shared_ptr<task::CScheduler> taskManager)
   : _taskManager(std::move(taskManager))
{
}

const std::string& CTask::getRestKeyword()
{
   return RestKeyword;
}

void CTask::configurePocoDispatcher(poco::CRestDispatcher& dispatcher)
{
   REGISTER_DISPATCHER_HANDLER(dispatcher, "GET", (RestKeyword), CTask::getAllTasks)
   REGISTER_DISPATCHER_HANDLER(dispatcher, "GET", (RestKeyword)("*"), CTask::getOneTask)
}

boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> CTask::endPoints()
{
   if (_endPoints != nullptr)
      return _endPoints;

   _endPoints = boost::make_shared<std::vector<boost::shared_ptr<IRestEndPoint>>>();
   _endPoints->push_back(MAKE_ENDPOINT(kGet, "tasks", getTasksV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, "tasks/{uuids}/result", getTasksResultsV2));
   _endPoints->push_back(MAKE_ENDPOINT(kGet, "tasks/{uuids}", getTasksV2));
   _endPoints->push_back(MAKE_ENDPOINT(kDelete, "tasks/{uuid}/result", deleteTaskResultV2));
   _endPoints->push_back(MAKE_ENDPOINT(kDelete, "tasks/{uuid}", deleteTaskV2));

   return _endPoints;
}

boost::shared_ptr<shared::serialization::IDataSerializable> CTask::getOneTask(const std::vector<std::string>& parameters,
                                                                              const std::string& requestContent) const
{
   if (parameters.size() > 1)
   {
      const auto taskUid = parameters[1];
      const auto taskFound = _taskManager->getTask(taskUid);
      if (taskFound == nullptr)
         return poco::CRestResult::GenerateError("Task not found");

      return poco::CRestResult::GenerateSuccess(serialize(taskFound));
   }
   return poco::CRestResult::GenerateError("Invalid parameter count (need guid of the task in url)");
}

boost::shared_ptr<shared::serialization::IDataSerializable> CTask::getAllTasks(const std::vector<std::string>& parameters,
                                                                               const std::string& requestContent) const
{
   const auto taskList = _taskManager->getAllTasks();

   shared::CDataContainer collection;
   collection.createArray("task");

   for (const auto& it : taskList)
      collection.appendArray("task", serialize(it));

   return poco::CRestResult::GenerateSuccess(collection);
}

boost::shared_ptr<shared::CDataContainer> CTask::serialize(const boost::shared_ptr<const task::IInstance>& instance)
{
   auto container = shared::CDataContainer::make();
   container->set("uuid", instance->guid());
   container->set("name", instance->name());
   container->set("progression", instance->progression());
   container->set("message", instance->message());
   container->set("status", instance->status());
   container->set("creationDate", instance->creationDate());
   container->set("endDate", instance->endDate());
   return container;
}

boost::shared_ptr<web::rest::IAnswer> CTask::getTasksV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // ID
      const auto taskIds = request->pathVariableExists("uuids")
                              ? request->pathVariableAsList("uuids")
                              : nullptr;

      // Process the request
      auto tasks = taskIds ? _taskManager->getTasks(*taskIds) : _taskManager->getAllTasks();

      // Filtering
      const auto fromName = request->queryParam("from-name", std::string());

      const auto fromStatus = request->queryParamExists("from-status")
                                 ? boost::make_optional(task::ETaskStatus(request->queryParam("from-status")))
                                 : boost::optional<task::ETaskStatus>();

      tasks.erase(std::remove_if(tasks.begin(),
                                 tasks.end(),
                                 [this, &fromName, &fromStatus](const auto& task)
                                 {
                                    if (!fromName.empty() && fromName != task->name())
                                       return true;

                                    if (fromStatus && *fromStatus != task->status())
                                       return true;

                                    return false;
                                 }), tasks.end());

      if (tasks.empty())
         return boost::make_shared<CNoContentAnswer>();

      // Get requested props
      const auto props = request->queryParamAsList("prop");
      std::vector<boost::shared_ptr<shared::CDataContainer>> taskEntries;
      for (const auto& task : tasks)
      {
         auto taskEntry = boost::make_shared<shared::CDataContainer>();
         if (props->empty() || props->find("uuid") != props->end())
            taskEntry->set("uuid", task->guid());
         if (props->empty() || props->find("name") != props->end())
            taskEntry->set("name", _taskManager->translator()->translate(task->name(),
                                                                         request->acceptLanguages()));
         if (props->empty() || props->find("relatedComponent") != props->end())
            taskEntry->set("relatedComponent", task->relatedComponent());
         if (props->empty() || props->find("progression") != props->end())
            taskEntry->set("progression", task->progression());
         if (props->empty() || props->find("message") != props->end())
            taskEntry->set("message", _taskManager->translator()->translate(task->message(),
                                                                            request->acceptLanguages()));
         if (props->empty() || props->find("status") != props->end())
            taskEntry->set("status", task->status());
         if (props->empty() || props->find("creationDate") != props->end())
            taskEntry->set("creationDate", task->creationDate());
         if (props->empty() || props->find("endDate") != props->end())
            taskEntry->set("endDate", task->endDate());

         taskEntries.push_back(taskEntry);
      }

      if (taskEntries.empty())
         return boost::make_shared<CNoContentAnswer>();

      if (taskIds && taskIds->size() == 1)
         return CHelpers::getLongRunningOperationAnswer(*tasks.begin(),
                                                        taskEntries.at(0));

      shared::CDataContainer container;
      container.set("tasks", taskEntries);
      return boost::make_shared<CSuccessAnswer>(container);
   }

   catch (const shared::exception::COutOfRange& exception)
   {
      YADOMS_LOG(error) << "Error processing getTasks request : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest);
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Error processing getTasks request : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get tasks");
   }
}

boost::shared_ptr<web::rest::IAnswer> CTask::deleteTaskV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      const auto uuid = request->pathVariable("uuid", std::string());
      if (uuid.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "task uuid was not provided");

      const auto task = _taskManager->getTask(uuid);
      if (task == nullptr)
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "Unknown task uuid");

      task->cancel(task::IInstance::NoWait);

      return boost::make_shared<CNoContentAnswer>();
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to delete task");
   }
}

boost::shared_ptr<web::rest::IAnswer> CTask::getTasksResultsV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      // ID
      const auto taskIds = request->pathVariableExists("uuids")
                              ? request->pathVariableAsList("uuids")
                              : nullptr;

      // Process the request
      auto tasks = taskIds ? _taskManager->getTasks(*taskIds) : _taskManager->getAllTasks();

      // Filtering
      const auto fromName = request->queryParam("from-name", std::string());

      tasks.erase(std::remove_if(tasks.begin(),
                                 tasks.end(),
                                 [this, &fromName](const auto& task)
                                 {
                                    if (!fromName.empty() && fromName != task->name())
                                       return true;

                                    if (task->status() == task::ETaskStatus::kStarted)
                                       return true;

                                    return false;
                                 }), tasks.end());

      if (tasks.empty())
         return boost::make_shared<CNoContentAnswer>();

      // Get requested props
      const auto props = request->queryParamAsList("prop");
      std::vector<boost::shared_ptr<shared::CDataContainer>> taskEntries;
      for (const auto& task : tasks)
      {
         auto taskEntry = boost::make_shared<shared::CDataContainer>();
         if (props->empty() || props->find("uuid") != props->end())
            taskEntry->set("uuid", task->guid());
         if (props->empty() || props->find("name") != props->end())
            taskEntry->set("name", task->name());
         if (props->empty() || props->find("progression") != props->end())
            taskEntry->set("progression", task->progression());
         if (props->empty() || props->find("message") != props->end())
            taskEntry->set("message", task->message());
         if (props->empty() || props->find("status") != props->end())
            taskEntry->set("status", task->status());
         if (props->empty() || props->find("creationDate") != props->end())
            taskEntry->set("creationDate", task->creationDate());
         if (props->empty() || props->find("endDate") != props->end())
            taskEntry->set("endDate", task->endDate());

         taskEntries.push_back(taskEntry);
      }

      return CHelpers::formatGetMultiItemsAnswer(taskIds->size() == 1,
                                                 taskEntries,
                                                 "tasks");
   }

   catch (const shared::exception::COutOfRange& exception)
   {
      YADOMS_LOG(error) << "Error processing getTasksResults request : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest);
   }
   catch (const std::exception& exception)
   {
      YADOMS_LOG(error) << "Error processing getTasksResults request : " << exception.what();
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to get tasks results");
   }
}

boost::shared_ptr<web::rest::IAnswer> CTask::deleteTaskResultV2(const boost::shared_ptr<IRequest>& request) const
{
   try
   {
      const auto uuid = request->pathVariable("uuid", std::string());
      if (uuid.empty())
         return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                                 "task uuid was not provided");

      _taskManager->deleteTask(uuid);

      return boost::make_shared<CNoContentAnswer>();
   }
   catch (const std::invalid_argument&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kBadRequest,
                                              "Fail to delete task");
   }
   catch (const std::exception&)
   {
      return boost::make_shared<CErrorAnswer>(shared::http::ECodes::kInternalServerError,
                                              "Fail to delete task result");
   }
}
