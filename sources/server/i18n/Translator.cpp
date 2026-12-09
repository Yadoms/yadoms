// ReSharper disable CppClangTidyClangDiagnosticInvalidSourceEncoding
// ReSharper disable CppClangTidyBugproneThrowingStaticInitialization
#include "stdafx.h"
#include "Translator.h"

#include <regex>
#include <shared/i18n/Labels.h>
#include "Labels.h"
#include "shared/Log.h"

using namespace i18n;


void CTranslator::loadCommonDictionnaryEn()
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

void CTranslator::loadCommonDictionnaryFr()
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

void CTranslator::loadCommonDictionnaries()
{
   if (!_dictionnaries.empty())
      return;

   loadCommonDictionnaryEn();
   loadCommonDictionnaryFr();

   _dictionnaries =
   {
      {"en", _dictionaryEn},
      {"fr", _dictionaryFr}
   };
}

const std::string& CTranslator::translateCommonLabel(const std::string& key,
                                                     const std::vector<std::string>& locales) const
{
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

   YADOMS_LOG(warning) << "Fail to translate key " << key << " for locales {" << boost::algorithm::join(locales, ", ") << "}";

   // Try english
   if (std::find_if(locales.begin(),
                    locales.end(),
                    [](const std::string& l) { return l.substr(0, 2) == "en"; }) == locales.end())
   {
      if (const auto fallback = _dictionaryEn.find(key); fallback != _dictionaryEn.end())
         return fallback->second;
   }

   return key; // NOLINT(bugprone-return-const-ref-from-parameter)
}

CTranslator::CTranslator()
{
   loadCommonDictionnaries();
}

void CTranslator::setPluginManager(const std::shared_ptr<pluginSystem::CManager>& pluginManager)
{
   std::atomic_store(&_pluginManager, pluginManager);
}

const std::string CTranslator::translate(const std::string& labelId,
                                         const std::vector<std::string>& locales) const
{
   return translate(labelId,
                    {},
                    locales);
}

std::string CTranslator::translate(const std::string& labelId,
                                   const std::map<std::string, std::string>& labelData,
                                   const std::vector<std::string>& locales) const
{
   auto translatedLabelId = translateLabelId(labelId,
                                             locales);

   if (labelData.empty())
      return translatedLabelId; // NOLINT(clang-diagnostic-nrvo)

   return applyData(translatedLabelId,
                    labelData);
}


std::string CTranslator::translateLabelId(const std::string& labelId,
                                          const std::vector<std::string>& locales) const
{
   try
   {
      std::smatch matches;
      if (!std::regex_match(labelId,
                            matches,
                            std::regex(R"(^([^:.]+(?:\.[^:.]+)*):(.+)$)")))
      {
         YADOMS_LOG(error) << "CTask::translateLabelId : Invalid label ID : " << labelId;
         return labelId;
      }
      std::string domainPath = matches[1].str();
      std::string labelPath = matches[2].str();

      if (domainPath.empty() || labelPath.empty())
      {
         YADOMS_LOG(error) << "CTask::translateLabelId : Invalid label ID : " << labelId;
         return labelId;
      }

      // Common/shared domains
      if (domainPath == "common" || domainPath == "shared")
         return translateCommonLabel(labelId,
                                     locales);

      // Other domains
      std::vector<std::string> domain;
      static const std::regex DomainRegex(R"([^.]+)");
      auto begin = std::sregex_iterator(domainPath.begin(),
                                        domainPath.end(),
                                        DomainRegex);
      auto end = std::sregex_iterator();
      for (auto it = begin; it != end; ++it)
         domain.push_back(it->str());

      if (domain.size() == 2 && domain.at(0) == "plugin")
      {
         if (!std::atomic_load(&_pluginManager))
         {
            YADOMS_LOG(error) << "CTask::translate : Plugin manager not set";
            return labelId;
         }

         const auto& pluginType = domain.at(1);
         const auto pluginLabels = std::atomic_load(&_pluginManager)->getPluginList().at(pluginType)->getLabels(locales);

         return pluginLabels->get(labelPath);
      }
      else
      {
         YADOMS_LOG(error) << "CTask::translateLabelId : Invalid label ID : " << labelId;
         return labelId;
      }
   }
   catch (const std::exception& e)
   {
      YADOMS_LOG(error) << "CTask::translateLabelId : Invalid label ID : " << labelId;
      YADOMS_LOG(error) << "CTask::translateLabelId : Exception occurred : " << e.what();
      return labelId;
   }
}

std::string CTranslator::applyData(const std::string& label,
                                   const std::map<std::string, std::string>& data,
                                   const std::string& keyEncapsulationStartToken,
                                   const std::string& keyEncapsulationendToken)
{
   std::string result = label;
   for (const auto& [replaceKey, replaceValue] : data)
   {
      std::string fullKey = keyEncapsulationStartToken;
      fullKey.append(replaceKey);
      fullKey.append(keyEncapsulationendToken);

      while (true)
      {
         const auto foundIt = result.find(fullKey);
         if (foundIt == std::string::npos)
            break;

         result.replace(foundIt,
                        fullKey.size(),
                        replaceValue);
      }
   }

   boost::smatch m;
   if (const boost::regex r(keyEncapsulationStartToken + "([^}]*)" + keyEncapsulationendToken);
      boost::regex_search(result, m, r))
      throw std::invalid_argument(std::string("Key \"") + std::string(m[1].first, m[1].second) + "\" not defined in \"" + label + "\"");

   return result;
}
