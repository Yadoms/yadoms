#include "stdafx.h"
#include "NotificationCenter.h"
#include <shared/exception/NullReference.hpp>

using namespace notification;

void CNotificationCenter::postNotification(const boost::shared_ptr<INotification>& notification) const
{
   if (!notification)
      throw shared::exception::CNullReference("Notification can not be null");

   //make the observers list copy, and release mutex
   boost::mutex::scoped_lock lock(_mutex);
   const std::vector localList(_observers);
   lock.unlock();

   for (const auto& i : localList)
      i->observe(notification);
}


void CNotificationCenter::subscribeObserver(const boost::shared_ptr<IObserver>& observer)
{
   boost::mutex::scoped_lock lock(_mutex);

   if (!observer)
      throw shared::exception::CNullReference("Observer can not be null");

   _observers.push_back(observer);
}


void CNotificationCenter::unsubscribeObserver(const boost::shared_ptr<IObserver>& observer)
{
   boost::mutex::scoped_lock lock(_mutex);

   if (!observer)
      throw shared::exception::CNullReference("Observer can not be null");

   for (auto i = _observers.begin(); i != _observers.end(); ++i)
   {
      if (*i != observer)
         continue;

      _observers.erase(i);
      return;
   }
}
