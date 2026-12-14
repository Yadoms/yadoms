#pragma once
#include <condition_variable>
#include <mutex>
#include <thread>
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

   private:
      //-----------------------------------------------------------------------------
      /// \brief		                     Worker thread loop
      //-----------------------------------------------------------------------------
      void workerLoop();

      //-----------------------------------------------------------------------------
      /// \brief		                     Schedule the next occurence
      //-----------------------------------------------------------------------------
      void scheduleOnNextMinute();

      std::thread _workerThread;
      std::mutex _mutex;
      std::condition_variable _cv;
      bool _running = false;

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
