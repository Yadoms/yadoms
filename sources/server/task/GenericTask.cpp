#include "stdafx.h"
#include "GenericTask.h"

#include <utility>

using namespace task;

CGenericTask::CGenericTask(std::string name,
                           std::function<void(TaskProgressFunc)> taskFct)
   : _taskName(std::move(name)),
     _taskFct(std::move(taskFct))
{
}

std::string CGenericTask::getName() const
{
   return _taskName;
}

std::string CGenericTask::relatedComponent() const
{
   return "yadoms";
}

void CGenericTask::doWork(TaskProgressFunc reportProgressFct)
{
   _taskFct(reportProgressFct);
}

void CGenericTask::onSetTaskId(const std::string& taskId)
{
}

bool CGenericTask::isCancellable() const
{
   return false;
}
