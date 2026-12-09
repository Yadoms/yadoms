#pragma once

#include "TaskStatus.h"
#include "IInstance.h"

namespace task
{
   //------------------------------
   ///\brief Class which contains task data
   //------------------------------
   class CInstanceNotificationData final
   {
   public:
      explicit CInstanceNotificationData(const IInstance& instance);

      ~CInstanceNotificationData() = default;

      CInstanceNotificationData(const CInstanceNotificationData&) = delete;
      CInstanceNotificationData(CInstanceNotificationData&&) = delete;
      CInstanceNotificationData& operator=(const CInstanceNotificationData&) = delete;
      CInstanceNotificationData& operator=(CInstanceNotificationData&&) = delete;

      std::string getGuid() const;
      boost::optional<float> getProgression() const;
      std::string getMessage() const;
      std::string getExceptionMessage() const;
      ETaskStatus getStatus() const;
      boost::shared_ptr<shared::CDataContainer> getTaskData() const;
      std::string getName() const;
      std::string getRelatedComponent() const;
      boost::posix_time::ptime getCreationDate() const;
      boost::posix_time::ptime getEndDate() const;

   private:
      std::string _guid;
      boost::optional<float> _currentProgression;
      std::string _currentMessage;
      std::string _currentException;
      ETaskStatus _currentStatus;
      boost::shared_ptr<shared::CDataContainer> _taskData;
      std::string _name;
      std::string _relatedComponent;
      boost::posix_time::ptime _creationDate;
      boost::posix_time::ptime _endDate;
   };
}
