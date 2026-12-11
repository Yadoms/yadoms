#pragma once
#include <Poco/Util/Timer.h>
#include <boost/date_time/posix_time/posix_time.hpp>

namespace dateTime
{
   //-----------------------------------------------------------------------------
   /// \class   Start a date time notifier (send notification every minute)
   //-----------------------------------------------------------------------------
   class CDateTimeNotifier
   {
   public:
      CDateTimeNotifier();

      CDateTimeNotifier(const CDateTimeNotifier&) = delete;
      CDateTimeNotifier(CDateTimeNotifier&&) = delete;
      CDateTimeNotifier& operator=(const CDateTimeNotifier&) = delete;
      CDateTimeNotifier& operator=(CDateTimeNotifier&&) = delete;


      virtual ~CDateTimeNotifier();

      //-----------------------------------------------------------------------------
      /// \brief		                     Start the date/time notification service
      //-----------------------------------------------------------------------------
      void start();

      //-----------------------------------------------------------------------------
      /// \brief		                     Stop the date/time notification service
      //-----------------------------------------------------------------------------
      void stop();

      //-----------------------------------------------------------------------------
      /// \brief		                     Task runner
      //-----------------------------------------------------------------------------
      void taskRun(Poco::Util::TimerTask& task);

   private:
      //-----------------------------------------------------------------------------
      /// \brief		                     Schedule the next occurence
      //-----------------------------------------------------------------------------
      void scheduleOnNextMinute();


      //--------------------------------------------------------------
      /// \Brief		The datetime task
      //--------------------------------------------------------------
      Poco::Util::TimerTask::Ptr _dateTimeTask;

      //--------------------------------------------------------------
      /// \Brief		The datetime timer
      //--------------------------------------------------------------
      boost::shared_ptr<Poco::Util::Timer> _dateTimeTimer;

      //--------------------------------------------------------------
      /// \Brief		The next minute to wait
      //--------------------------------------------------------------
      boost::posix_time::ptime _nextMinute;

      //--------------------------------------------------------------
      /// \Brief		One minute offset
      //--------------------------------------------------------------
      static const boost::posix_time::time_duration _oneMinuteOffset;
   };
}
