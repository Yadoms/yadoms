#pragma once

#include "../INotification.h"
#include "../change/Notification.hpp"

namespace notification::summary
{
   //-----------------------------
   ///\brief Interface for basic notification (handle a typed object)
   //-----------------------------
   class CNotification final : public INotification
   {
   public:
      //-----------------------------
      ///\brief Constructor
         ///\param [in] acquisitionSummary   The notification object
      //-----------------------------
      explicit CNotification(const std::vector<boost::shared_ptr<database::entities::CAcquisitionSummary>>& acquisitionSummary)
         : _acquisitionSummary(acquisitionSummary)
      {
      }

      ~CNotification() override = default;

      //-----------------------------
      ///\brief All the summary data computed
      //-----------------------------
      const std::vector<boost::shared_ptr<database::entities::CAcquisitionSummary>>& getAcquisitionSummaries() const
      {
         return _acquisitionSummary;
      }

   private:
      //-----------------------------
      ///\brief All the summary data computed
      //-----------------------------
      std::vector<boost::shared_ptr<database::entities::CAcquisitionSummary>> _acquisitionSummary;
   };
}
