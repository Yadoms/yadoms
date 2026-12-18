#pragma once
#include "ITask.h"

namespace task
{
   //------------------------------
   ///\brief Class which handle generic task
   //------------------------------
   class CGenericTask final : public ITask
   {
   public:
      //------------------------------
      ///\brief                  Constructor
      ///\param [in] name        The task name (ie: yadoms.update)
      ///\param [in] taskFct     The function to use (task real content)
      //------------------------------      
      CGenericTask(std::string name,
                   std::function<void(TaskProgressFunc)> taskFct);

      ~CGenericTask() override = default;

      CGenericTask(const CGenericTask&) = delete;
      CGenericTask(CGenericTask&&) = delete;
      CGenericTask& operator=(const CGenericTask&) = delete;
      CGenericTask& operator=(CGenericTask&&) = delete;

      // ITask implementation
      std::string getName() const override;
      std::string relatedComponent() const override;
      void doWork(TaskProgressFunc reportProgressFct) override;
      void onSetTaskId(const std::string& taskId) override;
      bool isCancellable() const override;
      // ITask implementation

   private:
      std::string _taskName;

      std::function<void(TaskProgressFunc)> _taskFct;
   };
}
