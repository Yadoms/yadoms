#include "stdafx.h"
#include "ExportAcquisitionsHandler.h"
#include <utility>
#include "database/IAcquisitionRequester.h"
#include "i18n/Labels.h"

using namespace task::exportAcquisitions;

CExportAcquisitionsHandler::CExportAcquisitionsHandler(boost::shared_ptr<database::IKeywordRequester> keywordRequester,
                                                       boost::shared_ptr<database::IAcquisitionRequester> acquisitionRequester,
                                                       int keywordId)
   : _keywordRequester(std::move(keywordRequester)),
     _acquisitionRequester(std::move(acquisitionRequester)),
     _keywordId(keywordId)
{
}

std::string CExportAcquisitionsHandler::taskName() const
{
   return "acquisitions";
}

std::string CExportAcquisitionsHandler::i18nLabel() const
{
   return i18n::CLabels::ExportDataAcquisitions;
}

int CExportAcquisitionsHandler::maxTries()
{
   return 1;
}

bool CExportAcquisitionsHandler::checkEnoughSpace(const boost::filesystem::path& tempFolder)
{
   return true;
}

void CExportAcquisitionsHandler::collectDataTo(const boost::filesystem::path& tempFolder,
                                               std::function<void(int)> onProgressionPercentFct)
{
   std::ofstream outfile((tempFolder / "exportAcquisitions.csv").string());

   // Header line
   outfile << "keyword,date,value";

   // Data lines
   const auto keywords = _keywordRequester->getKeyword(_keywordId);
   if (keywords->HistoryDepth() == shared::plugin::yPluginApi::EHistoryDepth::kNoHistory)
   {
      outfile << std::endl << _keywordId << "," << keywords->LastAcquisitionDate() << "," << keywords->LastAcquisitionValue();
      onProgressionPercentFct(100);
      return;
   }

   auto nbLinesDone = 0;
   _acquisitionRequester->exportAcquisitions(
      _keywordId,
      [this, &outfile, &nbLinesDone, &onProgressionPercentFct](const boost::posix_time::ptime& date,
                                                               const std::string& value,
                                                               const int nbTotalLines)
      {
         outfile << std::endl << _keywordId << "," << date << "," << value;
         ++nbLinesDone;
         onProgressionPercentFct(nbLinesDone * 100 / nbTotalLines);
      });
}
