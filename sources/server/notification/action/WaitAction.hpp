#pragma once

#include "EventAction.hpp"
#include <shared/event/EventHandler.hpp>

namespace notification::action
{
   
   //-----------------------------
   ///\brief Provide a notification action using self contained event handler
   ///\template T The notification content type
   //-----------------------------
   template<class T>
   class CWaitAction : public CEventAction< T >
   {
   public:
      //-----------------------------
      ///\brief Constructor
      //-----------------------------
      CWaitAction()
         :CEventAction< T >(_eventHandler, shared::event::kUserFirstId)
      {
      }

      ~CWaitAction() override
      {
      }

      //-----------------------------------------------------
      ///\brief               Wait for simple acquisition (without summaries)
      ///\param[in] timeout  Set an optional timeout delay. Can use these special values :
      ///             - pos_infin : no timeout
      ///             - min_date_time : no wait, function returns immediately
      ///             is set to min_date_time special value.
      ///\return the new acquisition, null pointer if timeout
      //-----------------------------------------------------
      virtual boost::shared_ptr< T > wait(const boost::posix_time::time_duration& timeout = boost::date_time::pos_infin)
      {
         if (_eventHandler.waitForEvents(timeout) == shared::event::kTimeout)
            return boost::shared_ptr< T >();

         return _eventHandler.getEventData<boost::shared_ptr< T > >();
      }


   private:
      //-----------------------------
      ///\brief Event handler
      //-----------------------------
      shared::event::CEventHandler _eventHandler;
   };

}
