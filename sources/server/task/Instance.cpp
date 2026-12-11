#include "stdafx.h"
#include "ITask.h"
#include "Instance.h"
#include "TaskEvent.h"
#include <shared/currentTime/Provider.h>
#include <shared/Log.h>
#include "notification/Helpers.hpp"
#include <shared/DataContainer.h>

#include <utility>
#include "i18n/Labels.h"

#include "InstanceNotificationData.h"

using namespace task;

CInstance::CInstance(const boost::shared_ptr<ITask>& task,
                     boost::shared_ptr<shared::event::CEventHandler> eventHandler,
                     const int eventCode,
                     std::string guid)
   : CThreadBase("Task " + task->getName()),
     _currentIsRunning(false),
     _currentProgression(0.0f),
     _taskData(shared::CDataContainer::make()),
     _task(task),
     _eventHandler(std::move(eventHandler)),
     _eventCode(eventCode),
     _guid(std::move(guid)),
     _currentStatus(ETaskStatus::kStarted),
     _creationDate(shared::currentTime::Provider().now())
{
   BOOST_ASSERT(_task);
}

CInstance::~CInstance()
{
   CThreadBase::stop();
}

void CInstance::start()
{
   CThreadBase::start();
}

boost::shared_ptr<ITask> CInstance::getTask() const
{
   std::scoped_lock lock(_taskDataMutex);
   return _task;
}

std::string CInstance::guid() const
{
   std::scoped_lock lock(_taskDataMutex);
   return _guid;
}

boost::optional<float> CInstance::progression() const
{
   std::scoped_lock lock(_taskDataMutex);
   return _currentProgression;
}

std::string CInstance::message() const
{
   std::scoped_lock lock(_taskDataMutex);
   return _currentMessage;
}

std::string CInstance::exceptionMessage() const
{
   std::scoped_lock lock(_taskDataMutex);
   return _currentException;
}

ETaskStatus CInstance::status() const
{
   std::scoped_lock lock(_taskDataMutex);
   return _currentStatus;
}

std::string CInstance::name() const
{
   std::scoped_lock lock(_taskDataMutex);
   return _task->getName();
}

std::string CInstance::relatedComponent() const
{
   std::scoped_lock lock(_taskDataMutex);
   return _task->relatedComponent();
}

boost::shared_ptr<shared::CDataContainer> CInstance::taskData() const
{
   std::scoped_lock lock(_taskDataMutex);
   return _taskData;
}

boost::posix_time::ptime CInstance::creationDate() const
{
   std::scoped_lock lock(_taskDataMutex);
   return _creationDate;
}

boost::posix_time::ptime CInstance::endDate() const
{
   std::scoped_lock lock(_taskDataMutex);
   return _endDate;
}

bool CInstance::cancel(int waitForStopSeconds)
{
   {
      std::scoped_lock lock(_taskDataMutex);
      if (!_task->isCancellable())
         throw std::runtime_error("Try to cancel non-cancellable task");
   }

   CThreadBase::requestToStop();

   if (waitForStopSeconds == NoWait)
      return true;

   return CThreadBase::waitForStop(waitForStopSeconds);
}

void CInstance::onTaskProgressUpdated(bool isRunning,
                                      boost::optional<float> progression,
                                      const std::string& message,
                                      const std::string& exception,
                                      boost::shared_ptr<shared::CDataContainer> taskData)
{
   {
      std::scoped_lock lock(_taskDataMutex);

      if (!isRunning)
      {
         if (_currentStatus == ETaskStatus::kStarted)
            _endDate = shared::currentTime::Provider().now();

         _currentStatus = ETaskStatus::kFail;
      }
      else
      {
         if (progression)
         {
            if (progression >= 100.0f)
            {
               if (_currentStatus == ETaskStatus::kStarted)
                  _endDate = shared::currentTime::Provider().now();

               _currentStatus = ETaskStatus::kSuccess;
            }
         }
      }
      _currentIsRunning = isRunning;
      _currentProgression = progression;
      _currentMessage = message;
      _currentException = exception;
      _taskData = std::move(taskData);

      if (_currentProgression)
         YADOMS_LOG(debug) << _task->getName() << " report progression " << _currentProgression.get() << " with message " << _currentMessage;
      else
         YADOMS_LOG(debug) << _task->getName() << " report progression none with message " << _currentMessage;
   }

   notification::CHelpers::postNotification(boost::make_shared<CInstanceNotificationData>(*this));
}

void CInstance::doWork()
{
   BOOST_ASSERT(_task);
   YADOMS_LOG_CONFIGURE(_task->getName())

   try
   {
      //task event started
      {
         std::scoped_lock lock(_taskDataMutex);
         _currentStatus = ETaskStatus::kStarted;
      }
      _eventHandler->postEvent(_eventCode, CTaskEvent(_guid));

      onTaskProgressUpdated(true, 0.0f, i18n::CLabels::TaskStarted, std::string(), shared::CDataContainer::make());

      // Execute task code
      _task->onSetTaskId(guid());

      _task->doWork([this](bool isRunning,
                           boost::optional<float> progression,
                           const std::string& message,
                           const std::string& exception,
                           boost::shared_ptr<shared::CDataContainer> taskData)
      {
         onTaskProgressUpdated(isRunning,
                               progression,
                               message,
                               exception,
                               std::move(taskData));
      });

      //check if task is still running (modified by callback)
      bool stillRunning;
      {
         std::scoped_lock lock(_taskDataMutex);
         stillRunning = _currentIsRunning && _currentStatus != ETaskStatus::kSuccess;
      }

      if (stillRunning)
      {
         {
            std::scoped_lock lock(_taskDataMutex);

            if (_currentStatus == ETaskStatus::kStarted)
               _endDate = shared::currentTime::Provider().now();

            _currentStatus = ETaskStatus::kSuccess;
         }
         onTaskProgressUpdated(true, 100.0, i18n::CLabels::TaskEnd, std::string(), shared::CDataContainer::make());
      }

      //task event stopped
      _eventHandler->postEvent(_eventCode, CTaskEvent(_guid));
   }
   catch (boost::thread_interrupted&)
   {
      // End-of-thread exception was not catch by task,
      // it's a developer's error, we have to report it
      YADOMS_LOG(error) << _task->getName() << " didn't catch boost::thread_interrupted.";
      onTaskProgressUpdated(false, 100.0, i18n::CLabels::TaskInterrupted, "Task interrupted.", shared::CDataContainer::make());
      _eventHandler->postEvent(_eventCode, CTaskEvent(_guid));
   }
   catch (std::exception& e)
   {
      // Task crashed
      YADOMS_LOG(error) << _task->getName() << " crashed in doWork with exception : " << e.what();
      onTaskProgressUpdated(false, 100.0, i18n::CLabels::TaskCrashed, e.what(), shared::CDataContainer::make());
      _eventHandler->postEvent(_eventCode, CTaskEvent(_guid));
   }
   catch (...)
   {
      // Plugin crashed
      YADOMS_LOG(error) << _task->getName() << " crashed in doWork with unknown exception.";
      onTaskProgressUpdated(false, 100.0, i18n::CLabels::TaskUnkownError, "unknown exception not catched", shared::CDataContainer::make());
      _eventHandler->postEvent(_eventCode, CTaskEvent(_guid));
   }
}
