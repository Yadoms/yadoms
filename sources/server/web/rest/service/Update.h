#pragma once
#include "IRestService.h"
#include "update/IUpdateManager.h"
#include "task/Scheduler.h"
#include "task/IRunningTaskMutex.h"

namespace web::rest::service
{
   //-----------------------------------------------------------------------------
   /// \brief  REST handler class for update and check for update
   //-----------------------------------------------------------------------------      
   class CUpdate final : public IRestService
   {
   public:
      //-----------------------------------------------------------------------------
      /// \brief  Constructor
            /// \param [in] updateManager   The update manager
            /// \param [in] taskScheduler   The task scheduler
      //-----------------------------------------------------------------------------      
      explicit CUpdate(boost::shared_ptr<update::IUpdateManager> updateManager,
                       boost::shared_ptr<task::CScheduler> taskScheduler);

      CUpdate(const CUpdate&) = delete;
      CUpdate(CUpdate&&) = delete;
      CUpdate& operator=(const CUpdate&) = delete;
      CUpdate& operator=(CUpdate&&) = delete;

      ~CUpdate() override = default;


      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      std::string findYadomsPackageUrl(const std::string& version) const;
      std::pair<bool, std::string> findComponentPackageUrl(const std::string& componentTag,
                                                           const std::string& componentName,
                                                           const std::string& version) const;

      static void extractVersions(const boost::shared_ptr<shared::CDataContainer>& updates,
                                  const std::string& path);
      static void extractComponentVersions(const boost::shared_ptr<shared::CDataContainer>& updates,
                                           const std::string& componentTag);
      static boost::shared_ptr<shared::CDataContainer> formatUpdates(const boost::shared_ptr<shared::CDataContainer>& availableUpdates);
      boost::shared_ptr<IAnswer> forceCheckForUpdatesV2(const boost::shared_ptr<IRequest>& request) const;

      boost::shared_ptr<IAnswer> getAvailableUpdatesV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> updateYadomsV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> updateComponentV2(
         const std::string& componentName,
         std::map<std::string, boost::shared_ptr<task::IRunningTaskMutex>>& updateComponentsInProgressTaskUidHandler,
         const std::function<std::string()>& updateTask) const;
      boost::shared_ptr<IAnswer> removeComponentV2(
         const std::string& componentName,
         std::map<std::string, boost::shared_ptr<task::IRunningTaskMutex>>& updateComponentsInProgressTaskUidHandler,
         const std::function<std::string()>& removeTask) const;
      boost::shared_ptr<IAnswer> updatePluginV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> removePluginV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> updateWidgetV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> removeWidgetV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> updateScriptInterpreterV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> removeScriptInterpreterV2(const boost::shared_ptr<IRequest>& request);

      boost::shared_ptr<update::IUpdateManager> _updateManager;
      boost::shared_ptr<task::CScheduler> _taskScheduler;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;

      boost::shared_ptr<task::IRunningTaskMutex> _updateYadomsInProgressTaskUidHandler;
      std::map<std::string, boost::shared_ptr<task::IRunningTaskMutex>> _updatePluginsInProgressTaskUidHandler;
      std::map<std::string, boost::shared_ptr<task::IRunningTaskMutex>> _updateWidgetsInProgressTaskUidHandler;
      std::map<std::string, boost::shared_ptr<task::IRunningTaskMutex>> _updateScriptInterpretersInProgressTaskUidHandler;
   };
}
