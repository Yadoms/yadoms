#pragma once

#include "IAction.h"

namespace notification::action
{
   //-----------------------------
   ///\brief Provide a notification using a function pointer
      ///\template T The notification content type
   //-----------------------------
   template <class T>
   class CFunctionPointerNotifier : public IAction<T>
   {
   public:
      //---------------------------------
      ///\brief Define a function prototype for updating a download progress
      //---------------------------------
      typedef boost::function1<void, boost::shared_ptr<T>> FunctionPtr;


      //-----------------------------
      ///\brief Constructor
         ///\param [in] functor  The function pointer
      //-----------------------------
      explicit CFunctionPointerNotifier(FunctionPtr functor)
         : _functor(functor)
      {
      }

      ~CFunctionPointerNotifier() override
      {
      }

      //IAction<T> implementation
      void sendNotification(boost::shared_ptr<T> notification) override
      {
         _functor(notification);
      }

      // [END] - IAction<T> implementation

   private:
      //-----------------------------
      ///\brief The function pointer
      //-----------------------------
      FunctionPtr _functor;
   };
}
