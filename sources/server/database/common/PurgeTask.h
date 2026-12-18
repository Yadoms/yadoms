#pragma once

#include "database/IAcquisitionRequester.h"
#include "database/IDatabaseRequester.h"

namespace database::common
{
   class CPurgeTask final
   {
   public:
      //--------------------------------------------------------------
      /// \brief	Constructor
         /// \param [in]	acquisitionRequester the acquisition requester 
         /// \param [in]	sqlRequester         the sql requester 
      //--------------------------------------------------------------
      CPurgeTask(const boost::shared_ptr<IAcquisitionRequester>& acquisitionRequester,
                 const boost::shared_ptr<IDatabaseRequester>& sqlRequester);

      CPurgeTask(const CPurgeTask&) = delete;
      CPurgeTask(CPurgeTask&&) = delete;
      CPurgeTask& operator=(const CPurgeTask&) = delete;
      CPurgeTask& operator=(CPurgeTask&&) = delete;

      ~CPurgeTask() = default;

      void run() const;

   private:
      //--------------------------------------------------------------
      /// \Brief		   Acquisition requester
      //--------------------------------------------------------------
      boost::shared_ptr<IAcquisitionRequester> _acquisitionRequester;

      //--------------------------------------------------------------
      /// \Brief		   Sql requester
      //--------------------------------------------------------------
      boost::shared_ptr<IDatabaseRequester> _sqlRequester;

      //--------------------------------------------------------------
      /// \Brief		   Acquisition lifetime (in days)
      //--------------------------------------------------------------
      int _acquisitionLifetimeDays;
   };
}
