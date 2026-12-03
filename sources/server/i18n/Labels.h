#pragma once
#include "shared/DataContainer.h"

namespace i18n
{
   //-----------------------------------------------------------------------------
   /// \brief Class which contains i18n strings that a client can use
   //----------------------------------------------------------------------------
   class CLabels
   {
   public:
      static const std::string UpdatePluginInstall;
      static const std::string UpdatePluginUpdate;
      static const std::string UpdatePluginRemove;
      static const std::string UpdatePluginRemoveFailed;
      static const std::string UpdatePluginDownload;
      static const std::string UpdatePluginDownloadFailed;
      static const std::string UpdatePluginDeploy;
      static const std::string UpdatePluginDeployFailed;
      static const std::string UpdatePluginFinalize;
      static const std::string UpdatePluginSuccess;

      static const std::string UpdateWidgetInstall;
      static const std::string UpdateWidgetUpdate;
      static const std::string UpdateWidgetRemove;
      static const std::string UpdateWidgetRemoveFailed;
      static const std::string UpdateWidgetDownload;
      static const std::string UpdateWidgetDownloadFailed;
      static const std::string UpdateWidgetDeploy;
      static const std::string UpdateWidgetDeployFailed;
      static const std::string UpdateWidgetSuccess;

      static const std::string UpdateScriptInterpreterInstall;
      static const std::string UpdateScriptInterpreterUpdate;
      static const std::string UpdateScriptInterpreterRemove;
      static const std::string UpdateScriptInterpreterRemoveFailed;
      static const std::string UpdateScriptInterpreterDownload;
      static const std::string UpdateScriptInterpreterDownloadFailed;
      static const std::string UpdateScriptInterpreterDeploy;
      static const std::string UpdateScriptInterpreterDeployFailed;
      static const std::string UpdateScriptInterpreterSuccess;
      static const std::string UpdateScriptInterpreterFinalize;

      static const std::string UpdateYadomsUpdate;
      static const std::string UpdateYadomsUpdateFailed;
      static const std::string UpdateYadomsUpdateAvailable;
      static const std::string UpdateYadomsUpToDate;
      static const std::string UpdateYadomsDownload;
      static const std::string UpdateYadomsDownloadFailed;
      static const std::string UpdateYadomsExtract;
      static const std::string UpdateYadomsExtractFailed;
      static const std::string UpdateYadomsDeploy;
      static const std::string UpdateYadomsDeployFailed;
      static const std::string UpdateYadomsExit;

      static const std::string DatabaseBackupSuccess;
      static const std::string DatabaseBackupFail;

      static const std::string RestorePrepare;
      static const std::string RestoreDecompress;
      static const std::string RestoreSuccess;
      static const std::string RestoreRestarting;

      static const std::string ExportDataBackup;
      static const std::string ExportDataAcquisitions;
      static const std::string ExportDataLogs;

      static const std::string ExportDataPrepare;
      static const std::string ExportDataCopyFiles;
      static const std::string ExportDataCompress;
      static const std::string ExportDataClean;
      static const std::string ExportDataSuccess;

      static const std::string ExtraQuerySuccess;
      static const std::string ExtraQueryFail;

      static const std::string TaskInterrupted;
      static const std::string TaskCrashed;
      static const std::string TaskUnkownError;
      static const std::string TaskEnd;
      static const std::string TaskStarted;
   };
}
