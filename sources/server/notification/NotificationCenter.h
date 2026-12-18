#pragma once

#include "IObserver.h"
#include "INotification.h"

namespace notification
{
   //-----------------------------
   ///\brief Notification center
   //-----------------------------
   class CNotificationCenter
   {
   public:
      CNotificationCenter() = default;

      CNotificationCenter(const CNotificationCenter&) = delete;
      CNotificationCenter(CNotificationCenter&&) = delete;
      CNotificationCenter& operator=(const CNotificationCenter&) = delete;
      CNotificationCenter& operator=(CNotificationCenter&&) = delete;

      virtual ~CNotificationCenter() = default;

      //-----------------------------
      ///\brief Post a notification
      ///\param [in] notification  The notification to post
      //-----------------------------
      void postNotification(const boost::shared_ptr<INotification>& notification) const;

      //-----------------------------
      ///\brief Subscribe an observer
      ///\param [in] observer  The observer to register
      //-----------------------------
      void subscribeObserver(const boost::shared_ptr<IObserver>& observer);

      //-----------------------------
      ///\brief Unsubscribe an observer
      ///\param [in] observer  The observer to unregister
      //-----------------------------
      void unsubscribeObserver(const boost::shared_ptr<IObserver>& observer);

   private:
      std::vector<boost::shared_ptr<IObserver>> _observers;
      mutable boost::mutex _mutex;
   };
}
