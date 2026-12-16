#pragma once

#include "IRestService.h"
#include "task/Scheduler.h"

namespace web::rest::service
{
   class CTask final : public IRestService
   {
   public:
      explicit CTask(boost::shared_ptr<task::CScheduler> taskManager);
      ~CTask() override = default;

      CTask(const CTask&) = delete;
      CTask(CTask&&) = delete;
      CTask& operator=(const CTask&) = delete;
      CTask& operator=(CTask&&) = delete;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      boost::shared_ptr<task::CScheduler> _taskManager;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;

      boost::shared_ptr<IAnswer> getTasksV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> deleteTaskV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getTasksResultsV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> deleteTaskResultV2(const boost::shared_ptr<IRequest>& request) const;
   };
}
