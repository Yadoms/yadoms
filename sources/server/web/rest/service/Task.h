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
      void configurePocoDispatcher(poco::CRestDispatcher& dispatcher) override;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

      static const std::string& getRestKeyword();
      boost::shared_ptr<shared::serialization::IDataSerializable> getOneTask(const std::vector<std::string>& parameters,
                                                                             const std::string& requestContent) const;
      boost::shared_ptr<shared::serialization::IDataSerializable> getAllTasks(const std::vector<std::string>& parameters,
                                                                              const std::string& requestContent) const;

   private:
      boost::shared_ptr<task::CScheduler> _taskManager;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;
      static inline const std::string _restKeyword = "task";

      static boost::shared_ptr<shared::CDataContainer> serialize(const boost::shared_ptr<const task::IInstance>& instance);
      boost::shared_ptr<IAnswer> getTasksV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> deleteTaskV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getTasksResultsV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> deleteTaskResultV2(const boost::shared_ptr<IRequest>& request) const;
   };
}
