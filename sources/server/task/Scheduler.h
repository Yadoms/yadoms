#pragma once
#include "Instance.h"
#include "ITask.h"
#include "dataAccessLayer/IEventLogger.h"
#include "i18n/ITranslator.h"

namespace task
{
   //------------------------------
   ///\brief Class which handle tasks (create, run,...)
   //------------------------------
   class CScheduler final : public shared::CThreadBase
   {
   public:
      explicit CScheduler(boost::shared_ptr<dataAccessLayer::IEventLogger> eventLogger,
                          std::shared_ptr<i18n::ITranslator> translator);

      CScheduler(const CScheduler&) = delete;
      CScheduler(CScheduler&&) = delete;
      CScheduler& operator=(const CScheduler&) = delete;
      CScheduler& operator=(CScheduler&&) = delete;

      ~CScheduler() override;

      //--------------------------------------------------------------
      ///\brief	   Run a task
      ///\param [in] taskToRun : the task to run
      ///\return     true if the task has been created and false if the task has not be created. The uniqueId has the id of the previous task if the expected task was unique
      //--------------------------------------------------------------
      std::pair<bool /*newTaskCreated*/, std::string /*uniqueId*/> runTask(const boost::shared_ptr<ITask>& taskToRun);

      //--------------------------------------------------------------
      ///\brief	   Cancel a running task
      ///\param [in] taskUuid : the task to stop
      ///\param [in] waitForStopSeconds : wait for task stopped (or NoWait, or InfiniteWait)
      ///\return     true if the task has been successfully stopped
      //--------------------------------------------------------------
      bool cancelTask(const std::string& taskUuid,
                      int waitForStopSeconds) const;

      //--------------------------------------------------------------
      ///\brief	   Delete a stopped task
      ///\param [in] taskUuid : the task to stop
      ///\throw std::invalid_argument if task currently running (not deletable)
      //--------------------------------------------------------------
      void deleteTask(const std::string& taskUuid);

      //--------------------------------------------------------------
      /// \brief			Ask a task by its guid
      ///\param [in] uniqueId : the task id 
      /// \return    	A Shared ptr to the task or null of the task does not exist
      //--------------------------------------------------------------
      boost::shared_ptr<IInstance> getTask(const std::string& uniqueId);
      std::vector<boost::shared_ptr<IInstance>> getTasks(const std::set<std::string>& ids);

      //--------------------------------------------------------------
      /// \brief			Ask for the list of all tasks
      /// \return    	A List of all tasks
      //--------------------------------------------------------------
      std::vector<boost::shared_ptr<IInstance>> getAllTasks();

      std::shared_ptr<i18n::ITranslator> translator();

   protected:
      //--------------------------------------------------------------
      /// \brief			The main scheduler work
      //--------------------------------------------------------------
      void doWork() override;

   private:
      //--------------------------------------------------------------
      /// \brief	Event IDs
      //--------------------------------------------------------------
      enum
      {
         kTaskEvent = shared::event::kUserFirstId,
         kRunTask,
         kCleanFinishedTasks
      };

      //--------------------------------------------------------------
      /// \brief			Map of all tasks (key are task uuid as string)
      //--------------------------------------------------------------
      std::map<std::string, boost::shared_ptr<CInstance>> _tasks;
      mutable std::mutex _tasksMutex;

      //------------------------------------------
      ///\brief   A reference to the main event logger (to report start and stop status)
      //------------------------------------------
      boost::shared_ptr<dataAccessLayer::IEventLogger> _eventLogger;

      //------------------------------------------
      ///\brief   A reference to the local task event handler (to report start and stop status of a task)
      //------------------------------------------
      boost::shared_ptr<shared::event::CEventHandler> _taskEventHandler;

      std::shared_ptr<i18n::ITranslator> _translator;
   };
}
