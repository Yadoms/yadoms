// ReSharper disable CppClangTidyClangDiagnosticInvalidSourceEncoding
// ReSharper disable CppClangTidyBugproneThrowingStaticInitialization
#include "stdafx.h"
#include "Translater.h"
#include <shared/i18n/Labels.h>
#include "Labels.h"
#include "shared/Log.h"

using namespace i18n;


void CTranslater::loadDictionnaryEn()
{
   _dictionaryEn =
   {
      {shared::i18n::CLabels::SerialPortFailToOpen, "Unable to open serial link {{port}}. Check hardware or configuration."},
      {shared::i18n::CLabels::SerialPortConnectionClosed, "Connection with hardware closed (serial link)"},
      {shared::i18n::CLabels::SerialPortConnectionError, "Hardware connection error (serial link)"},
      {
         shared::i18n::CLabels::SerialPortFailToCommunicateWithHardware,
         "Unable to communicate with hardware. Check the hardware and its configuration"
      },
      {shared::i18n::CLabels::SerialPortError, "Error communicating with hardware"},

      {shared::i18n::CLabels::TcpConnectionClosed, "TCP connection closed"},
      {shared::i18n::CLabels::TcpConnectionError, "TCP connection error"},
      {shared::i18n::CLabels::TcpOperationAborted, "Operation cancelled (error)"},


      {CLabels::UpdatePluginInstall, "Installing plugin..."},
      {CLabels::UpdatePluginUpdate, "Updating plugin..."},
      {CLabels::UpdatePluginRemove, "Removing plugin..."},
      {CLabels::UpdatePluginRemoveFailed, "Remove plugin failed"},
      {CLabels::UpdatePluginDownload, "Downloading plugin..."},
      {CLabels::UpdatePluginDownloadFailed, "Download plugin failed"},
      {CLabels::UpdatePluginDeploy, "Deploying plugin..."},
      {CLabels::UpdatePluginDeployFailed, "Deploy plugin failed"},
      {CLabels::UpdatePluginFinalize, "Finalizing..."},
      {CLabels::UpdatePluginSuccess, "Success"},

      {CLabels::UpdateWidgetInstall, "Installing widget ..."},
      {CLabels::UpdateWidgetUpdate, "Updating widget ..."},
      {CLabels::UpdateWidgetRemove, "Removing widget ..."},
      {CLabels::UpdateWidgetRemoveFailed, "Remove widget failed"},
      {CLabels::UpdateWidgetDownload, "Downloading widget ..."},
      {CLabels::UpdateWidgetDownloadFailed, "Download widget failed"},
      {CLabels::UpdateWidgetDeploy, "Deploying widget ..."},
      {CLabels::UpdateWidgetDeployFailed, "Deploy widget failed"},
      {CLabels::UpdateWidgetSuccess, "Success"},

      {CLabels::UpdateScriptInterpreterInstall, "Installing script interpreter ..."},
      {CLabels::UpdateScriptInterpreterUpdate, "Updating script interpreter ..."},
      {CLabels::UpdateScriptInterpreterRemove, "Removing script interpreter ..."},
      {CLabels::UpdateScriptInterpreterRemoveFailed, "Remove script interpreter failed"},
      {CLabels::UpdateScriptInterpreterDownload, "Downloading script interpreter ..."},
      {CLabels::UpdateScriptInterpreterDownloadFailed, "Download script interpreter failed"},
      {CLabels::UpdateScriptInterpreterDeploy, "Deploying script interpreter ..."},
      {CLabels::UpdateScriptInterpreterDeployFailed, "Deploy script interpreter failed"},
      {CLabels::UpdateScriptInterpreterSuccess, "Success"},
      {CLabels::UpdateScriptInterpreterFinalize, "Finalizing ..."},

      {CLabels::UpdateYadomsUpdate, "Updating Yadoms ..."},
      {CLabels::UpdateYadomsUpdateFailed, "Yadoms update has failed"},
      {CLabels::UpdateYadomsDownload, "Downloading Yadoms ..."},
      {CLabels::UpdateYadomsDownloadFailed, "Download Yadoms failed"},
      {CLabels::UpdateYadomsExtract, "Extracting Yadoms ..."},
      {CLabels::UpdateYadomsExtractFailed, "Yadoms Extract has failed"},
      {CLabels::UpdateYadomsDeploy, "Deploying Yadoms ..."},
      {CLabels::UpdateYadomsDeployFailed, "Deploy Yadoms failed"},
      {CLabels::UpdateYadomsExit, "Exiting Yadoms ..."},

      {CLabels::DatabaseBackupSuccess, "Backup succeeded"},
      {CLabels::DatabaseBackupFail, "Backup failed"},

      {CLabels::RestorePrepare, "Preparing restoration..."},
      {CLabels::RestoreDecompress, "Uncompressing files..."},
      {CLabels::RestoreSuccess, "Restoration succeeded"},
      {CLabels::RestoreRestarting, "Restarting Yadoms..."},

      {CLabels::ExportDataBackup, "backup"},
      {CLabels::ExportDataAcquisitions, "acquisitions"},
      {CLabels::ExportDataLogs, "logs"},
      {CLabels::ExportDataPrepare, "Preparing data to export..."},
      {CLabels::ExportDataCopyFiles, "Copy files..."},
      {CLabels::ExportDataCompress, "Compressing..."},
      {CLabels::ExportDataClean, "Cleaning..."},
      {CLabels::ExportDataSuccess, "Data export succeeded"},

      {CLabels::ExtraQuerySuccess, "{{extraquery}} succeeded"},
      {CLabels::ExtraQueryFail, "{{extraquery}} failed"},

      {CLabels::TaskInterrupted, "Task interrupted"},
      {CLabels::TaskCrashed, "Task crashed"},
      {CLabels::TaskUnkownError, "Unknown Task error"},
      {CLabels::TaskEnd, "Task end"},
      {CLabels::TaskStarted, "Task started"},
   };
}

void CTranslater::loadDictionnaryFr()
{
   _dictionaryFr =
   {
      {shared::i18n::CLabels::SerialPortFailToOpen, "Impossible d'ouvrir la liaison série {{port}}. Vérififez le matériel ou la configuration."},
      {shared::i18n::CLabels::SerialPortConnectionClosed, "Connexion avec le matériel terminée (liaison série)"},
      {shared::i18n::CLabels::SerialPortConnectionError, "Erreur de connexion avec le matériel (liaison série)"},
      {
         shared::i18n::CLabels::SerialPortFailToCommunicateWithHardware,
         "Impossible de communiquer avec le matériel. Vérififez la présence du matériel ainsi que sa configuration"
      },
      {shared::i18n::CLabels::SerialPortError, "Erreur de communication avec le matériel"},

      {shared::i18n::CLabels::TcpConnectionClosed, "Connexion TCP fermée"},
      {shared::i18n::CLabels::TcpConnectionError, "Erreur de connexion TCP"},
      {shared::i18n::CLabels::TcpOperationAborted, "Opération annulée (erreur)"},


      {CLabels::UpdatePluginInstall, "Installation du plugin ..."},
      {CLabels::UpdatePluginUpdate, "Mise à jour du plugin ..."},
      {CLabels::UpdatePluginRemove, "Suppression du plugin ..."},
      {CLabels::UpdatePluginRemoveFailed, "La suppression du plugin a échoué"},
      {CLabels::UpdatePluginDownload, "Téléchargement du plugin ..."},
      {CLabels::UpdatePluginDownloadFailed, "Le téléchargement du plugin a échoué"},
      {CLabels::UpdatePluginDeploy, "Déploiement du plugin ..."},
      {CLabels::UpdatePluginDeployFailed, "Le déploiement du plugin a échoué"},
      {CLabels::UpdatePluginFinalize, "Finalisation ..."},
      {CLabels::UpdatePluginSuccess, "Succès"},

      {CLabels::UpdateWidgetInstall, "Installation du widget ..."},
      {CLabels::UpdateWidgetUpdate, "Mise à jour du widget ..."},
      {CLabels::UpdateWidgetRemove, "Suppression du widget ..."},
      {CLabels::UpdateWidgetRemoveFailed, "La suppression du widget a échoué"},
      {CLabels::UpdateWidgetDownload, "Téléchargement du widget ..."},
      {CLabels::UpdateWidgetDownloadFailed, "Le téléchargement du widget a échoué"},
      {CLabels::UpdateWidgetDeploy, "Déploiement du widget ..."},
      {CLabels::UpdateWidgetDeployFailed, "Le déploiement du widget a échoué"},
      {CLabels::UpdateWidgetSuccess, "Succès"},

      {CLabels::UpdateScriptInterpreterInstall, "Installation de l'interpréteur de scripts ..."},
      {CLabels::UpdateScriptInterpreterUpdate, "Mise à jour de l'interpréteur de scripts ..."},
      {CLabels::UpdateScriptInterpreterRemove, "Suppression de l'interpréteur de scripts ..."},
      {CLabels::UpdateScriptInterpreterRemoveFailed, "La suppression de l'interpréteur de scripts a échoué"},
      {CLabels::UpdateScriptInterpreterDownload, "Téléchargement de l'interpréteur de scripts ..."},
      {CLabels::UpdateScriptInterpreterDownloadFailed, "Le téléchargement de l'interpréteur de scripts a échoué"},
      {CLabels::UpdateScriptInterpreterDeploy, "Déploiement de l'interpréteur de scripts ..."},
      {CLabels::UpdateScriptInterpreterDeployFailed, "Le déploiement de l'interpréteur de scripts a échoué"},
      {CLabels::UpdateScriptInterpreterSuccess, "Succès"},
      {CLabels::UpdateScriptInterpreterFinalize, "Finalisation ..."},

      {CLabels::UpdateYadomsUpdate, "Mise à jour de Yadoms ..."},
      {CLabels::UpdateYadomsUpdateFailed, "La mise à jour de Yadoms a échoué"},
      {CLabels::UpdateYadomsDownload, "Téléchargement de Yadoms ..."},
      {CLabels::UpdateYadomsDownloadFailed, "Le téléchargement de Yadoms a échoué"},
      {CLabels::UpdateYadomsExtract, "Extraction de Yadoms ..."},
      {CLabels::UpdateYadomsExtractFailed, "L'extraction de Yadoms a échoué"},
      {CLabels::UpdateYadomsDeploy, "Déploiement de Yadoms ..."},
      {CLabels::UpdateYadomsDeployFailed, "Le déploiement de Yadoms a échoué"},
      {CLabels::UpdateYadomsExit, "Arrêt Yadoms ..."},

      {CLabels::DatabaseBackupSuccess, "Sauvegarde réussie"},
      {CLabels::DatabaseBackupFail, "Echec de la sauvegarde"},

      {CLabels::RestorePrepare, "Preparing de la restauration..."},
      {CLabels::RestoreDecompress, "Décompression des fichiers..."},
      {CLabels::RestoreSuccess, "Restauration réussie"},
      {CLabels::RestoreRestarting, "Redémarrage de Yadoms..."},

      {CLabels::ExportDataBackup, "sauvegarde"},
      {CLabels::ExportDataAcquisitions, "acquisitions"},
      {CLabels::ExportDataLogs, "journaux"},
      {CLabels::ExportDataPrepare, "Préparation des données à exporter..."},
      {CLabels::ExportDataCopyFiles, "Copie des fichiers..."},
      {CLabels::ExportDataCompress, "Compression..."},
      {CLabels::ExportDataClean, "Nettoyage..."},
      {CLabels::ExportDataSuccess, "Export des données réussi"},

      {CLabels::ExtraQuerySuccess, "{{extraquery}} a réussi"},
      {CLabels::ExtraQueryFail, "Echec de {{extraquery}}"},

      {CLabels::TaskInterrupted, "Tâche interrompue"},
      {CLabels::TaskCrashed, "Tâche en erreur"},
      {CLabels::TaskUnkownError, "Erreur inconnue"},
      {CLabels::TaskEnd, "Tâche arrétée"},
      {CLabels::TaskStarted, "Tâche démarrée"},
   };
}

void CTranslater::loadDictionnaries()
{
   std::scoped_lock lock(_initDictionnariesMutex);
   if (!_dictionnaries.empty())
      return;

   loadDictionnaryEn();
   loadDictionnaryFr();

   _dictionnaries =
   {
      {"en", _dictionaryEn},
      {"fr", _dictionaryFr}
   };
}

const std::string& CTranslater::tryToTranslate(const std::string& key,
                                               const std::string& locale)
{
   loadDictionnaries();

   static const std::string Empty{};

   const auto& dictionaryIt = _dictionnaries.find(locale.substr(0, 2));
   if (dictionaryIt == _dictionnaries.end())
      return Empty;

   const auto translationIt = dictionaryIt->second.find(key);
   if (translationIt == dictionaryIt->second.end())
      return Empty;

   return translationIt->second;
}

const std::string& CTranslater::tryToTranslate(const std::string& key,
                                               const std::vector<std::string>& locales)
{
   loadDictionnaries();

   for (const auto& locale : locales)
   {
      if (const auto& dictionaryIt = _dictionnaries.find(locale.substr(0, 2)); dictionaryIt !=
         _dictionnaries.end())
      {
         if (const auto translationIt = dictionaryIt->second.find(key);
            translationIt != dictionaryIt->second.end())
            return translationIt->second;
      }
   }

   static const std::string Empty{};
   return Empty; // NOLINT(bugprone-return-const-ref-from-parameter)
}

const std::string& CTranslater::translate(const std::string& key,
                                          const std::string& locale)
{
   loadDictionnaries();

   const auto shortLocale = locale.substr(0, 2);

   const auto& dictionaryIt = _dictionnaries.find(shortLocale);
   assert(dictionaryIt != _dictionnaries.end()); // Fail to find dictionary for locale
   const auto& dictionary = dictionaryIt != _dictionnaries.end() ? dictionaryIt->second : _dictionaryEn;

   const auto translationIt = dictionary.find(key);
   assert(translationIt != dictionary.end()); // Fail to find translation for key

   if (translationIt != dictionary.end())
      return translationIt->second;

   YADOMS_LOG(warning) << "Fail to translate key " << key << " for locale " << shortLocale;

   // Try english
   if (shortLocale != "en")
   {
      if (const auto fallback = _dictionaryEn.find(key); fallback != _dictionaryEn.end())
         return fallback->second;
   }

   return key; // NOLINT(bugprone-return-const-ref-from-parameter)
}
