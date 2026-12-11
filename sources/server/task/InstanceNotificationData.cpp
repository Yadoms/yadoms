#include "stdafx.h"
#include "InstanceNotificationData.h"

using namespace task;

CInstanceNotificationData::CInstanceNotificationData(const IInstance& instance)
   : _guid(instance.guid()),
     _currentProgression(instance.progression()),
     _currentMessage(instance.message()),
     _currentException(instance.exceptionMessage()),
     _currentStatus(instance.status()),
     _taskData(instance.taskData()),
     _name(instance.name()),
     _relatedComponent(instance.relatedComponent()),
     _creationDate(instance.creationDate()),
     _endDate(instance.endDate())
{
}

std::string CInstanceNotificationData::getGuid() const
{
   return _guid;
}

boost::optional<float> CInstanceNotificationData::getProgression() const
{
   return _currentProgression;
}

std::string CInstanceNotificationData::getMessage() const
{
   return _currentMessage;
}

std::string CInstanceNotificationData::getExceptionMessage() const
{
   return _currentException;
}

ETaskStatus CInstanceNotificationData::getStatus() const
{
   return _currentStatus;
}

std::string CInstanceNotificationData::getName() const
{
   return _name;
}

std::string CInstanceNotificationData::getRelatedComponent() const
{
   return _relatedComponent;
}

boost::shared_ptr<shared::CDataContainer> CInstanceNotificationData::getTaskData() const
{
   return _taskData;
}

boost::posix_time::ptime CInstanceNotificationData::getCreationDate() const
{
   return _creationDate;
}

boost::posix_time::ptime CInstanceNotificationData::getEndDate() const
{
   return _endDate;
}
