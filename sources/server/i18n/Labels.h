#pragma once

namespace i18n
{
   //-----------------------------------------------------------------------------
   /// \brief Class which contains i18n strings that a client can use
   //----------------------------------------------------------------------------
   class CLabels
   {
   public:
      static inline const std::string UpdatePluginInstall = "common:plugin.install";
      static inline const std::string UpdatePluginUpdate = "common:plugin.update";
      static inline const std::string UpdatePluginRemove = "common:plugin.remove";
      static inline const std::string UpdatePluginRemoveFailed = "common:plugin.removeFailed";
      static inline const std::string UpdatePluginDownload = "common:plugin.download";
      static inline const std::string UpdatePluginDownloadFailed = "common:plugin.downloadFailed";
      static inline const std::string UpdatePluginDeploy = "common:plugin.deploy";
      static inline const std::string UpdatePluginDeployFailed = "common:plugin.deployFailed";
      static inline const std::string UpdatePluginFinalize = "common:plugin.finalize";
      static inline const std::string UpdatePluginSuccess = "common:plugin.success";

      static inline const std::string UpdateWidgetInstall = "common:widget.install";
      static inline const std::string UpdateWidgetUpdate = "common:widget.update";
      static inline const std::string UpdateWidgetRemove = "common:widget.remove";
      static inline const std::string UpdateWidgetRemoveFailed = "common:widget.removeFailed";
      static inline const std::string UpdateWidgetDownload = "common:widget.download";
      static inline const std::string UpdateWidgetDownloadFailed = "common:widget.downloadFailed";
      static inline const std::string UpdateWidgetDeploy = "common:widget.deploy";
      static inline const std::string UpdateWidgetDeployFailed = "common:widget.deployFailed";
      static inline const std::string UpdateWidgetSuccess = "common:widget.success";
      static inline const std::string UpdateScriptInterpreterInstall = "common:scriptInterpreter.install";
      static inline const std::string UpdateScriptInterpreterUpdate = "common:scriptInterpreter.update";
      static inline const std::string UpdateScriptInterpreterRemove = "common:scriptInterpreter.remove";
      static inline const std::string UpdateScriptInterpreterRemoveFailed = "common:scriptInterpreter.removeFailed";
      static inline const std::string UpdateScriptInterpreterDownload = "common:scriptInterpreter.download";
      static inline const std::string UpdateScriptInterpreterDownloadFailed = "common:scriptInterpreter.downloadFailed";
      static inline const std::string UpdateScriptInterpreterDeploy = "common:scriptInterpreter.deploy";
      static inline const std::string UpdateScriptInterpreterDeployFailed = "common:scriptInterpreter.deployFailed";
      static inline const std::string UpdateScriptInterpreterSuccess = "common:scriptInterpreter.success";
      static inline const std::string UpdateScriptInterpreterFinalize = "common:scriptInterpreter.finalize";
      static inline const std::string UpdateYadomsUpdate = "common:yadoms.update";
      static inline const std::string UpdateYadomsUpdateFailed = "common:yadoms.updateFailed";
      static inline const std::string UpdateYadomsUpdateAvailable = "common:yadoms.updateAvailable";
      static inline const std::string UpdateYadomsUpToDate = "common:yadoms.upToDate";
      static inline const std::string UpdateYadomsDownload = "common:yadoms.download";
      static inline const std::string UpdateYadomsDownloadFailed = "common:yadoms.downloadFailed";
      static inline const std::string UpdateYadomsExtract = "common:yadoms.extract";
      static inline const std::string UpdateYadomsExtractFailed = "common:yadoms.extractFailed";
      static inline const std::string UpdateYadomsDeploy = "common:yadoms.deploy";
      static inline const std::string UpdateYadomsDeployFailed = "common:yadoms.deployFailed";
      static inline const std::string UpdateYadomsExit = "common:yadoms.exit";
      static inline const std::string DatabaseBackupSuccess = "common:database.backup.success";
      static inline const std::string DatabaseBackupFail = "common:database.backup.fail";
      static inline const std::string RestorePrepare = "common:task.restore.prepare";
      static inline const std::string RestoreDecompress = "common:task.restore.decompress";
      static inline const std::string RestoreSuccess = "common:task.restore.success";
      static inline const std::string RestoreRestarting = "common:task.restore.restarting";
      static inline const std::string ExportDataBackup = "common:task.exportData.backup";
      static inline const std::string ExportDataAcquisitions = "common:task.exportData.acquisitions";
      static inline const std::string ExportDataLogs = "common:task.exportData.logs";
      static inline const std::string ExportDataPrepare = "common:task.exportData.prepare";
      static inline const std::string ExportDataCopyFiles = "common:task.exportData.copyfiles";
      static inline const std::string ExportDataCompress = "common:task.exportData.compress";
      static inline const std::string ExportDataClean = "common:task.exportData.clean";
      static inline const std::string ExportDataSuccess = "common:task.exportData.success";
      static inline const std::string ExtraQuerySuccess = "common:plugins.extraquery.success";
      static inline const std::string ExtraQueryFail = "common:plugins.extraquery.fail";
      static inline const std::string TaskInterrupted = "common:task.interrupted";
      static inline const std::string TaskCrashed = "common:task.crash";
      static inline const std::string TaskUnkownError = "common:task.unknownError";
      static inline const std::string TaskEnd = "common:task.end";
      static inline const std::string TaskStarted = "common:task.started";
   };
}
