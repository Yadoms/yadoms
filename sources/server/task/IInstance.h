#pragma once
#include "TaskStatus.h"
#include <shared/DataContainer.h>

namespace task
{
   //------------------------------
   ///\brief Class which handle one task
   //------------------------------
   class IInstance
   {
   public:
      virtual ~IInstance() = default;

      //---------------------------------
      ///\brief Get the unique identifier of the instance
      //---------------------------------
      virtual std::string guid() const = 0;

      //---------------------------------
      ///\brief Get the current progression
      //---------------------------------
      virtual boost::optional<float> progression() const = 0;

      //---------------------------------
      ///\brief Get the current message
      //---------------------------------
      virtual std::string message() const = 0;

      //---------------------------------
      ///\brief Get the current exception message
      //---------------------------------
      virtual std::string exceptionMessage() const = 0;

      //------------------------------------------
      ///\brief   Obtain Status
      //------------------------------------------
      virtual ETaskStatus status() const = 0;

      //---------------------------------
      ///\brief Get the current name of the task
      //---------------------------------
      virtual std::string name() const = 0;

      //---------------------------------
      ///\brief Get the related component (for example, for a plugin instance task, it will return the plugin instance ID)
      //---------------------------------
      virtual std::string relatedComponent() const = 0;

      //-------------------------------------
      /// \brief	Obtain the task custom data
      //-------------------------------------
      virtual boost::shared_ptr<shared::CDataContainer> taskData() const = 0;

      //---------------------------------
      ///\brief Get the creation date of the task
      //---------------------------------
      virtual boost::posix_time::ptime creationDate() const = 0;

      //---------------------------------
      ///\brief Get the end date of the task (Invalid date if not finished)
      //---------------------------------
      virtual boost::posix_time::ptime endDate() const = 0;

      //---------------------------------
      ///\brief Cancel task
      //---------------------------------
      static constexpr int NoWait = -1;
      static constexpr int InfiniteWait = 0;
      virtual bool cancel(int waitForStopSeconds) = 0;
   };
} //namespace task
