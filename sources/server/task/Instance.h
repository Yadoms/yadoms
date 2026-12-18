#pragma once
#include <shared/ThreadBase.h>
#include "ITask.h"
#include <shared/event/EventHandler.hpp>
#include "IInstance.h"
#include "TaskStatus.h"

namespace task
{
   //------------------------------
   ///\brief Class which handle one task
   //------------------------------
   class CInstance final : public shared::CThreadBase, public IInstance
   {
   public:
      explicit CInstance(const boost::shared_ptr<ITask>& task,
                         boost::shared_ptr<shared::event::CEventHandler> eventHandler,
                         int eventCode,
                         std::string guid);

      ~CInstance() override;

      CInstance(const CInstance&) = delete;
      CInstance(CInstance&&) = delete;
      CInstance& operator=(const CInstance&) = delete;
      CInstance& operator=(CInstance&&) = delete;

      //---------------------------------
      ///\brief Get the current task
      //---------------------------------
      void start() override;
      boost::shared_ptr<ITask> getTask() const;

      // IInstance implementation
      std::string guid() const override;
      boost::optional<float> progression() const override;
      std::string message() const override;
      std::string exceptionMessage() const override;
      ETaskStatus status() const override;
      boost::shared_ptr<shared::CDataContainer> taskData() const override;
      std::string name() const override;
      std::string relatedComponent() const override;
      boost::posix_time::ptime creationDate() const override;
      boost::posix_time::ptime endDate() const override;
      bool cancel(int waitForStopSeconds) override;
      // [END] - IInstance implementation

   private:
      //---------------------------------
      ///\brief Static method which reports progress
      ///\param [in] isRunning : the actual task is still running (false in case of task error)
      ///\param [in] progression : the actual progression or NULL(boost::optional) if not supported by the task 
      ///\param [in] message : the actual message provided by the task (i18n string)
      ///\param [in] exception : the internal error message (not i18n)
      ///\param [in] taskData : some free data provided by task implementation
      //---------------------------------
      void onTaskProgressUpdated(bool isRunning,
                                 boost::optional<float> progression,
                                 const std::string& message,
                                 const std::string& exception,
                                 boost::shared_ptr<shared::CDataContainer> taskData);


      //--------------------------------------------------------------
      /// \brief			The current exception given by the task
      //--------------------------------------------------------------
      bool _currentIsRunning;

      //--------------------------------------------------------------
      /// \brief			The current task instance progression
      //--------------------------------------------------------------
      boost::optional<float> _currentProgression;

      //--------------------------------------------------------------
      /// \brief			The current message given by the task
      //--------------------------------------------------------------
      std::string _currentMessage;

      //--------------------------------------------------------------
      /// \brief			The current exception given by the task
      //--------------------------------------------------------------
      std::string _currentException;

      //--------------------------------------------------------------
      /// \brief			The current task custom data
      //--------------------------------------------------------------
      boost::shared_ptr<shared::CDataContainer> _taskData;

   protected:
      //--------------------------------------------------------------
      /// \brief			The main instance work
      //--------------------------------------------------------------
      void doWork() override;

   private:
      boost::shared_ptr<ITask> _task;

      boost::shared_ptr<shared::event::CEventHandler> _eventHandler;

      mutable std::recursive_mutex _taskDataMutex;
      int _eventCode;
      std::string _guid;
      ETaskStatus _currentStatus;
      boost::posix_time::ptime _creationDate;
      boost::posix_time::ptime _endDate = boost::posix_time::not_a_date_time;
   };
} //namespace task
