#include "stdafx.h"
#include "ITask.h"
#include "Instance.h"
#include "IInstance.h"
#include "IUnique.h"
#include <shared/ThreadBase.h>
#include "TaskEvent.h"
#include "database/entities/Entities.h"
#include <shared/Log.h>

#include "Scheduler.h"
#include <boost/uuid/random_generator.hpp>
#include <boost/uuid/uuid_io.hpp>

#include <utility>

using namespace task;

CScheduler::CScheduler(boost::shared_ptr<dataAccessLayer::IEventLogger> eventLogger,
                       std::shared_ptr<i18n::ITranslator> translator)
   : CThreadBase("Task_Scheduler"),
     _eventLogger(std::move(eventLogger)),
     _taskEventHandler(boost::make_shared<shared::event::CEventHandler>()),
     _translator(std::move(translator))
{
}

CScheduler::~CScheduler()
{
   CThreadBase::stop();
}

void CScheduler::doWork()
{
   YADOMS_LOG_CONFIGURE("taskScheduler")

   _taskEventHandler->createTimer(kCleanFinishedTasks,
                                  shared::event::CEventTimer::kPeriodic,
                                  boost::posix_time::hours(12));

   while (!isStopping())
   {
      try
      {
         switch (_taskEventHandler->waitForEvents())
         {
         case kTaskEvent:
            {
               std::scoped_lock lock(_tasksMutex);
               if (auto evt = _taskEventHandler->getEventData<CTaskEvent>();
                  _tasks.find(evt.getGuid()) == _tasks.end())
               {
                  //we have received an event from a task that is already finished
                  //nothing to do
               }
               else
               {
                  auto task = _tasks[evt.getGuid()];

                  if (task->status() == ETaskStatus::kStartedValue)
                  {
                     database::entities::CEventLogger entry;
                     entry.Code = database::entities::ESystemEventCode::kStarted;
                     entry.Who = task->getTask()->getName();
                     _eventLogger->addEvent(entry);
                  }
               }
               break;
            }
         case kCleanFinishedTasks:
            {
               std::scoped_lock lock(_tasksMutex);
               if (_tasks.empty())
                  break;

               // Erase obsolete finished tasks
               for (auto taskIterator = _tasks.begin(); taskIterator != _tasks.end();)
               {
                  const auto task = taskIterator->second;

                  if (shared::currentTime::Provider().now() - task->creationDate() < boost::posix_time::hours(24))
                  {
                     ++taskIterator;
                     continue;
                  }

                  if (task->status() == ETaskStatus::kStartedValue)
                  {
                     YADOMS_LOG(warning) << "Not finished task " << task->name() << ", created at "
                        << to_simple_string(task->creationDate()) << ", stop it now...";

                     task->stop();
                  }
                  else
                  {
                     YADOMS_LOG(debug) << "Clean finished task " << task->name() << ", finished at "
                        << to_simple_string(task->endDate());
                  }

                  taskIterator = _tasks.erase(taskIterator);
               }

               YADOMS_LOG(information) << "Finished tasks cleaned";

               break;
            }
         default:
            YADOMS_LOG(error) << "Unknown message id " << _taskEventHandler->getEventId();
            BOOST_ASSERT(false);
            break;
         }
      }
      catch (boost::thread_interrupted&)
      {
         YADOMS_LOG(information) << "Thread is stopping, stop all tasks...";
         std::scoped_lock lock(_tasksMutex);
         for (const auto& [uuid, instance] : _tasks)
            instance->stop();
      }
      catch (const std::exception& e)
      {
         YADOMS_LOG(error) << "taskScheduler crashed in doWork with exception : " << e.what();

         database::entities::CEventLogger entry;
         entry.Code = database::entities::ESystemEventCode::kThreadFailed;
         entry.Who = "taskScheduler";
         entry.What = std::string("Crashed in doWork with exception ") + e.what();
         _eventLogger->addEvent(entry);
      }
      catch (...)
      {
         YADOMS_LOG(error) << "task scheduler unknown exception";

         database::entities::CEventLogger entry;
         entry.Code = database::entities::ESystemEventCode::kThreadFailed;
         entry.Who = "taskScheduler";
         entry.What = "crash with unknown exception";
         _eventLogger->addEvent(entry);
      }
   }
}

std::pair<bool, std::string> CScheduler::runTask(const boost::shared_ptr<ITask>& taskToRun)
{
   BOOST_ASSERT(taskToRun.get() != nullptr);

   std::scoped_lock lock(_tasksMutex);

   std::string existingUid;
   //we check if the task is IUnique
   if (boost::dynamic_pointer_cast<IUnique>(taskToRun) != nullptr)
   {
      //the task is unique, we must check if it is not already running

      const auto foundTask = std::find_if(_tasks.begin(),
                                          _tasks.end(),
                                          [&taskToRun](const auto& task)
                                          {
                                             return task.second->getName() == taskToRun->getName();
                                          });

      if (foundTask != _tasks.end())
         existingUid = foundTask->first; // we have found the task that have already created
   }

   if (!existingUid.empty())
   {
      //the task can't be created because it is unique and it is already running
      //we return the uid of the older task
      return {false, existingUid};
   }

   //the task is not unique or does not exist in the list, so we can create another
   boost::uuids::random_generator uuidGenerator;
   const auto uniqueId = boost::uuids::to_string(uuidGenerator());

   const auto instance = boost::make_shared<CInstance>(taskToRun,
                                                       _taskEventHandler,
                                                       kTaskEvent,
                                                       uniqueId);
   _tasks[uniqueId] = instance;
   instance->start();

   return {true, uniqueId};
}

bool CScheduler::cancelTask(const std::string& taskUuid,
                            int waitForStopSeconds) const
{
   boost::shared_ptr<CInstance> task;
   {
      std::scoped_lock lock(_tasksMutex);
      task = _tasks.at(taskUuid);
   }
   return task->cancel(waitForStopSeconds);
}

void CScheduler::deleteTask(const std::string& taskUuid)
{
   std::scoped_lock lock(_tasksMutex);

   const auto task = _tasks.at(taskUuid);
   if (task->status() == ETaskStatus::kStarted)
      throw std::invalid_argument("Task is running");

   _tasks.erase(_tasks.find(taskUuid));
}

boost::shared_ptr<IInstance> CScheduler::getTask(const std::string& uniqueId)
{
   std::scoped_lock lock(_tasksMutex);

   if (_tasks.find(uniqueId) != _tasks.end())
      return _tasks[uniqueId];

   return {};
}

std::vector<boost::shared_ptr<IInstance>> CScheduler::getTasks(const std::set<std::string>& ids)
{
   std::scoped_lock lock(_tasksMutex);

   std::vector<boost::shared_ptr<IInstance>> list;

   for (const auto& id : ids)
   {
      if (_tasks.find(id) != _tasks.end())
         list.emplace_back(_tasks[id]);
   }

   return list;
}

std::vector<boost::shared_ptr<IInstance>> CScheduler::getAllTasks()
{
   std::scoped_lock lock(_tasksMutex);

   std::vector<boost::shared_ptr<IInstance>> list;

   std::transform(_tasks.begin(),
                  _tasks.end(),
                  back_inserter(list),
                  [](const auto& task)
                  {
                     return task.second;
                  });

   return list;
}

std::shared_ptr<i18n::ITranslator> CScheduler::translator()
{
   return _translator;
}
