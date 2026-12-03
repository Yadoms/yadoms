#pragma once
#include <Poco/Zip/ZipLocalFileHeader.h>
#include "IExportDataHandler.h"
#include "IPathProvider.h"
#include "database/IKeywordRequester.h"
#include "task/ITask.h"

namespace task::exportData
{
   //------------------------------------------
   ///\brief   Export data task
   //-----------------------------------------
   class CExportData final : public ITask
   {
   public:
      explicit CExportData(boost::shared_ptr<const IPathProvider> pathProvider,
                           std::unique_ptr<IExportDataHandler> exportDataHandler);
      ~CExportData() override = default;

      CExportData(const CExportData&) = delete;
      CExportData(CExportData&&) = delete;
      CExportData& operator=(const CExportData&) = delete;
      CExportData& operator=(CExportData&&) = delete;

      // ITask implementation
      std::string getName() const override;
      std::string relatedComponent() const override;
      void onSetTaskId(const std::string& taskId) override;
      void doWork(TaskProgressFunc reportProgressFct) override;
      bool isCancellable() const override;
      // [END] ITask implementation

   private:
      void doWork(int currentTry = 0);
      boost::filesystem::path prepare() const;
      boost::filesystem::path makeZipArchive(const boost::filesystem::path& tempFolder);
      static void cleanup(const boost::filesystem::path& tempFolder);

      //------------------------------------------
      ///\brief   Internal progress handler 
         ///\param [in] remaining   The remaining count (between 0 and total) for current operation
         ///\param [in] total       The total count for current operation
         ///\param [in] currentPart The current total progression
         ///\param [in] totalPart   The final progression when current operation ends
         ///\param [in] message     Optional message to display
      //------------------------------------------
      void onProgressionUpdatedInternal(int remaining,
                                        int total,
                                        float currentPart,
                                        float totalPart,
                                        const std::string& message = std::string());

      //------------------------------------------
      ///\brief   Report event
         ///\param [in] pSender     The sender
         ///\param [in] hdr         The event (Zip local file)
      //------------------------------------------
      void onZipEDone(const void* pSender,
                      const Poco::Zip::ZipLocalFileHeader& hdr);

      boost::shared_ptr<const IPathProvider> _pathProvider;
      std::unique_ptr<IExportDataHandler> _exportDataHandler;

      //------------------------------------------
      ///\brief   Manage progress report
      //------------------------------------------
      TaskProgressFunc _reportProgressFct;
      int _fileCountToZip;
      int _currentFileCount;
      float _lastProgressSent;
   };
}
