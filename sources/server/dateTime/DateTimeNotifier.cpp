#include "stdafx.h"
#include "DateTimeNotifier.h"
#include <chrono>
#include <cstdlib>
#include <shared/Log.h>
#include "notification/Helpers.hpp"
#include <shared/dateTime/DateTimeContainer.h>


using namespace dateTime;

const boost::posix_time::time_duration CDateTimeNotifier::_oneMinuteOffset = boost::posix_time::minutes(1);

CDateTimeNotifier::CDateTimeNotifier() = default;

CDateTimeNotifier::~CDateTimeNotifier()
{
   stop();
}

void CDateTimeNotifier::start()
{
   stop();

   //initialize the current minute (with second=0 and millisecond=0)
   const auto now = boost::posix_time::microsec_clock::universal_time();
   _nextMinute = boost::posix_time::ptime(now.date(), boost::posix_time::hours(now.time_of_day().hours()) + boost::posix_time::minutes(now.time_of_day().minutes()));
   {
      std::lock_guard<std::mutex> lock(_mutex);
      _running = true;
      scheduleOnNextMinute();
   }
   _workerThread = std::thread(&CDateTimeNotifier::workerLoop, this);
}

void CDateTimeNotifier::scheduleOnNextMinute()
{
   //TOFIX : Some drift was noticed : event called too early or late

   //in case of system date/time change, then reset the nextMinute to match systemDateTime
   const auto now = boost::posix_time::microsec_clock::universal_time();
   if (std::abs((now - _nextMinute).total_seconds()) > 10)
      _nextMinute = boost::posix_time::ptime(now.date(), boost::posix_time::hours(now.time_of_day().hours()) + boost::posix_time::minutes(now.time_of_day().minutes()));

   //reschedule the task
   _nextMinute += _oneMinuteOffset; //+1minute

   YADOMS_LOG(debug) << "DateTimeNotifier : schedule the task @" << boost::posix_time::to_simple_string(_nextMinute);
}

void CDateTimeNotifier::workerLoop()
{
   std::unique_lock<std::mutex> lock(_mutex);
   while (_running)
   {
      const auto now = boost::posix_time::microsec_clock::universal_time();
      const auto waitDuration = _nextMinute - now;
      if (waitDuration.total_milliseconds() > 0)
      {
         _cv.wait_for(lock, std::chrono::milliseconds(waitDuration.total_milliseconds()), [this]() { return !_running; });
         if (!_running)
            break;
      }

      const auto notifiedMinute = _nextMinute;
      lock.unlock();
      //use try catch, to allow rescheduling in case of any problem
      try
      {
         //do the job
         boost::shared_ptr<shared::dateTime::CDateTimeContainer> notif(new shared::dateTime::CDateTimeContainer(notifiedMinute));
         notification::CHelpers::postNotification(notif);
      }
      catch (...)
      {
      }
      lock.lock();
      if (!_running)
         break;

      //re-schedule next minute
      scheduleOnNextMinute();
   }
}

void CDateTimeNotifier::stop()
{
   {
      std::lock_guard<std::mutex> lock(_mutex);
      _running = false;
   }
   _cv.notify_all();
   if (_workerThread.joinable())
      _workerThread.join();
}
