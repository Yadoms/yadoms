#pragma once

#include "database/IAcquisitionRequester.h"
#include "database/IKeywordRequester.h"

namespace database::common
{
   class CSummaryDataTask final
   {
   public:
      //--------------------------------------------------------------
      /// \brief	Constructor
         /// \param acquisitionRequester  The acquisition requester
         /// \param keywordRequester      The keyword requester
      //--------------------------------------------------------------
      CSummaryDataTask(boost::shared_ptr<IAcquisitionRequester> acquisitionRequester,
                       boost::shared_ptr<IKeywordRequester> keywordRequester);

      CSummaryDataTask(const CSummaryDataTask&) = delete;
      CSummaryDataTask(CSummaryDataTask&&) = delete;
      CSummaryDataTask& operator=(const CSummaryDataTask&) = delete;
      CSummaryDataTask& operator=(CSummaryDataTask&&) = delete;

      ~CSummaryDataTask() = default;

      void run();

   private:
      //--------------------------------------------------------------
      /// \Brief		   Method for implementing first run process
      //--------------------------------------------------------------
      void executeFirstRunPass() const;

      //--------------------------------------------------------------
      /// \Brief		   Method for implementing common process (not first run)
      //--------------------------------------------------------------
      void executeCommonPass() const;

      //--------------------------------------------------------------
      /// \Brief		   Acquisition requester
      //--------------------------------------------------------------
      boost::shared_ptr<IAcquisitionRequester> _acquisitionRequester;

      //--------------------------------------------------------------
      /// \Brief		   Keyword requester
      //--------------------------------------------------------------
      boost::shared_ptr<IKeywordRequester> _keywordRequester;

      //--------------------------------------------------------------
      /// \Brief		   Keep the last date time used to compute summary day data
      //--------------------------------------------------------------
      bool _firstRun;
   };
}
