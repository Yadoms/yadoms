#pragma once
#include "task/ITask.h"
#include "pluginSystem/IInstance.h"

namespace task::plugins
{
   //------------------------------------------
   ///\brief   Extra query task
   //-----------------------------------------
   class CExtraQuery final : public ITask
   {
   public:
      explicit CExtraQuery(const boost::shared_ptr<pluginSystem::IInstance>& pluginInstance,
                           const boost::shared_ptr<shared::plugin::yPluginApi::IExtraQuery>& query);
      ~CExtraQuery() override = default;

      CExtraQuery(const CExtraQuery&) = delete;
      CExtraQuery(CExtraQuery&&) = delete;
      CExtraQuery& operator=(const CExtraQuery&) = delete;
      CExtraQuery& operator=(CExtraQuery&&) = delete;

      // ITask implementation
      std::string getName() const override;
      std::string relatedComponent() const override;
      void onSetTaskId(const std::string& taskId) override;
      void doWork(TaskProgressFunc pFunctor) override;
      bool isCancellable() const override;
      // [END] ITask implementation

   private:
      boost::shared_ptr<pluginSystem::IInstance> _pluginInstance;
      boost::shared_ptr<shared::plugin::yPluginApi::IExtraQuery> _query;
      std::string _taskName;
      std::string _relatedComponent;
      std::string _taskId;
   };
}
