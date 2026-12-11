#pragma once

#include "../basic/Notification.hpp"
#include "Type.h"

namespace notification::change
{
   //-----------------------------
   ///\brief Notification for CUD (Create/Update/Delete on object)
      ///\template T The notification content type
   //-----------------------------
   template <class T>
   class CNotification : public basic::CNotification<T>
   {
   public:
      //-----------------------------
      ///\brief Constructor
         ///\param [in] obj   The notification object
         ///\param [in] changeType   The type of CUD (create, update or delete) which affect the object
      //-----------------------------
      CNotification(boost::shared_ptr<T> obj,
                    const EChangeType& changeType)
         : basic::CNotification<T>(obj),
           _changeType(changeType)
      {
      }

      ~CNotification() override = default;

      //-----------------------------
      ///\brief Get the CUD type
         ///\return the CUD type
      //-----------------------------
      EChangeType getChangeType()
      {
         return _changeType;
      }

   private:
      //-----------------------------
      ///\brief The CUD type
      //-----------------------------
      EChangeType _changeType;
   };
}
