#pragma once

namespace notification::action
{
   //-----------------------------
   ///\brief Interface for notification Action
      ///\template T The notification content type
   //-----------------------------
   template <class T>
   class IAction
   {
   public:
      virtual ~IAction()
      {
      }

      //-----------------------------
      ///\brief Send notification
         ///\param [in] notification  The notification to send
      //-----------------------------
      virtual void sendNotification(boost::shared_ptr<T> notification) = 0;
   };
}
