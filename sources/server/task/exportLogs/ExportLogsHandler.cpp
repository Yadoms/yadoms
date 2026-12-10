#include "stdafx.h"
#include "ExportLogsHandler.h"
#include <utility>
#include <shared/Log.h>

#include "i18n/Labels.h"
#include "shared/tools/Filesystem.h"

using namespace task::exportLogs;

CExportLogsHandler::CExportLogsHandler(boost::shared_ptr<const IPathProvider> pathProvider)
   : _pathProvider(std::move(pathProvider))
{
}

std::string CExportLogsHandler::taskName() const
{
   return "logs";
}

std::string CExportLogsHandler::i18nLabel() const
{
   return i18n::CLabels::ExportDataLogs;
}

int CExportLogsHandler::maxTries()
{
   return 3;
}

bool CExportLogsHandler::checkEnoughSpace(const boost::filesystem::path& tempFolder)
{
   uintmax_t neededSpace = 0;

   YADOMS_LOG(information) << "Check space needed...";

   const auto needed = shared::tools::CFilesystem::directorySize(_pathProvider->logsPath());
   YADOMS_LOG(information) << "  - Logs : " << needed;
   neededSpace += needed;

   YADOMS_LOG(information) << "  Total : " << neededSpace;

   // Apply 5% margin
   return boost::filesystem::space(tempFolder).available > (neededSpace * 105 / 100);
}

void CExportLogsHandler::collectDataTo(const boost::filesystem::path& tempFolder,
                                       std::function<void(int)> onProgressionPercentFct)
{
   if (!shared::tools::CFilesystem::copyDirectoryRecursivelyTo(_pathProvider->logsPath(),
                                                               tempFolder / "logs"))
      throw std::runtime_error("Fail to copy logs to temp folder");

   onProgressionPercentFct(100);
}
