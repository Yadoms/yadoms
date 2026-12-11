#pragma once
#include "database/IAcquisitionRequester.h"
#include "database/IKeywordRequester.h"
#include "task/exportData/ExportData.h"

namespace task::exportAcquisitions
{
   //------------------------------------------
   ///\brief   Export acquisitions handler
   //-----------------------------------------
   class CExportAcquisitionsHandler final : public exportData::IExportDataHandler
   {
   public:
      explicit CExportAcquisitionsHandler(boost::shared_ptr<database::IKeywordRequester> keywordRequester,
                                          boost::shared_ptr<database::IAcquisitionRequester> acquisitionRequester,
                                          int keywordId);
      ~CExportAcquisitionsHandler() override = default;

      CExportAcquisitionsHandler(const CExportAcquisitionsHandler&) = delete;
      CExportAcquisitionsHandler(CExportAcquisitionsHandler&&) = delete;
      CExportAcquisitionsHandler& operator=(const CExportAcquisitionsHandler&) = delete;
      CExportAcquisitionsHandler& operator=(CExportAcquisitionsHandler&&) = delete;

      // IExportDataHandler implementation
      std::string taskName() const override;
      std::string i18nLabel() const override;
      int maxTries() override;
      bool checkEnoughSpace(const boost::filesystem::path& tempFolder) override;
      void collectDataTo(const boost::filesystem::path& tempFolder,
                         std::function<void(int)> onProgressionPercentFct) override;
      // [END] IExportDataHandler implementation

   private:
      boost::shared_ptr<database::IKeywordRequester> _keywordRequester;
      boost::shared_ptr<database::IAcquisitionRequester> _acquisitionRequester;
      int _keywordId;
   };
}
