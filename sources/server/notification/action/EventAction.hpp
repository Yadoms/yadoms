#pragma once

#include "IAction.h"
#include <shared/event/EventHandler.hpp>

namespace notification::action
{
   //-----------------------------
   ///\brief Provide a notification action using event handler
      ///\template T The notification content type
   //-----------------------------
   template <class T>
   class CEventAction : public IAction<T>
   {
   public:
      //-----------------------------
      ///\brief Constructor
         ///\param [in] eventHandler      The event handler to use
         ///\param [in] notificationCode  The event handler code to use
      //-----------------------------
      CEventAction(shared::event::CEventHandler& eventHandler,
                   const int notificationCode)
         : _eventHandler(eventHandler), _notificationCode(notificationCode)
      {
      }

      ~CEventAction() override
      {
      }

      //IAction<T> implementation
      void sendNotification(boost::shared_ptr<T> notification) override
      {
         _eventHandler.postEvent(_notificationCode, notification);
      }

      // [END] - IAction<T> implementation

   private:
      //-----------------------------
      ///\brief The event handler to use
      //-----------------------------
      shared::event::CEventHandler& _eventHandler;

      //-----------------------------
      ///\brief The event handler code to use
      //-----------------------------
      int _notificationCode;
   };


   //-----------------------------
   ///\brief Provide a notification action using event handler (as shared_ptr)
      ///\template T The notification content type
   //-----------------------------
   template <class T>
   class CEventPtrAction : public IAction<T>
   {
   public:
      //-----------------------------
      ///\brief Constructor
         ///\param [in] eventHandler      The event handler to use
         ///\param [in] notificationCode  The event handler code to use
      //-----------------------------
      CEventPtrAction(const boost::shared_ptr<shared::event::CEventHandler>& eventHandler,
                      const int notificationCode)
         : _eventHandler(eventHandler),
           _notificationCode(notificationCode)
      {
      }

      ~CEventPtrAction() override
      {
      }

      //IAction<T> implementation
      void sendNotification(boost::shared_ptr<T> notification) override
      {
         _eventHandler->postEvent(_notificationCode, notification);
      }

      // [END] - IAction<T> implementation

   private:
      //-----------------------------
      ///\brief The event handler to use
      //-----------------------------
      boost::shared_ptr<shared::event::CEventHandler> _eventHandler;

      //-----------------------------
      ///\brief The event handler code to use
      //-----------------------------
      int _notificationCode;
   };
}
