#pragma once
#include "IRestService.h"
#include "task/Scheduler.h"
#include "task/IRunningTaskMutex.h"
#include "IPathProvider.h"
#include "database/IAcquisitionRequester.h"
#include "database/IDatabaseRequester.h"
#include "database/IDataProvider.h"
#include "database/IKeywordRequester.h"
#include "IUploadFileManager.h"

namespace web::rest::service
{
   class CMaintenance final : public IRestService
   {
   public:
      explicit CMaintenance(boost::shared_ptr<const IPathProvider> pathProvider,
                            const boost::shared_ptr<database::IDataProvider>& dataProvider,
                            boost::shared_ptr<task::CScheduler> taskScheduler,
                            boost::shared_ptr<IUploadFileManager> uploadFileManager);

      CMaintenance(const CMaintenance&) = delete;
      CMaintenance(CMaintenance&&) = delete;
      CMaintenance& operator=(const CMaintenance&) = delete;
      CMaintenance& operator=(CMaintenance&&) = delete;

      ~CMaintenance() override = default;

      // IRestService implementation
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> endPoints() override;
      // [END] IRestService implementation

   private:
      boost::shared_ptr<IAnswer> getFilesPackage(const std::string& inputUrl,
                                                 const std::string& packageFilePrefix,
                                                 const std::string& resultArrayTag,
                                                 const boost::shared_ptr<task::IRunningTaskMutex>& taskInProgressHandler) const;
      boost::shared_ptr<IAnswer> startNotReenteringTask(const boost::shared_ptr<task::IRunningTaskMutex>& taskInProgressHandler,
                                                        const std::function<boost::shared_ptr<task::ITask>()>& taskFct) const;
      boost::shared_ptr<IAnswer> deleteFilesPackage(const std::string& inputUrl,
                                                    const std::string& packageFilePrefix) const;
      boost::shared_ptr<IAnswer> getBackupsV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> createBackupsV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> deleteBackupV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> restoreBackupV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> uploadBackupV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getLogsPackageV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> createLogsPackageV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> deleteLogsPackageV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> getAcquisitionsExportV2(const boost::shared_ptr<IRequest>& request) const;
      boost::shared_ptr<IAnswer> createAcquisitionsExportV2(const boost::shared_ptr<IRequest>& request);
      boost::shared_ptr<IAnswer> deleteAcquisitionsExportV2(const boost::shared_ptr<IRequest>& request) const;

      boost::shared_ptr<const IPathProvider> _pathProvider;
      boost::shared_ptr<database::IDataProvider> _dataProvider;
      boost::shared_ptr<database::IDatabaseRequester> _databaseRequester;
      boost::shared_ptr<database::IKeywordRequester> _keywordRequester;
      boost::shared_ptr<database::IAcquisitionRequester> _acquisitionRequester;
      boost::shared_ptr<task::CScheduler> _taskScheduler;
      boost::shared_ptr<IUploadFileManager> _uploadFileManager;
      boost::shared_ptr<std::vector<boost::shared_ptr<IRestEndPoint>>> _endPoints;

      boost::shared_ptr<task::IRunningTaskMutex> _backupInProgressTaskUidHandler;
      boost::shared_ptr<task::IRunningTaskMutex> _restoreBackupInProgressTaskUidHandler;
      boost::shared_ptr<task::IRunningTaskMutex> _packLogsInProgressTaskUidHandler;
      boost::shared_ptr<task::IRunningTaskMutex> _exportAcquisitionsInProgressTaskUidHandler;
   };
}
