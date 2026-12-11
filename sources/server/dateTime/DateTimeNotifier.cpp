#include "stdafx.h"
#include "DateTimeNotifier.h"
#include <cstdlib>
#include <shared/Log.h>
#include <Poco/Timestamp.h>
#include <Poco/Util/TimerTaskAdapter.h>
#include "notification/Helpers.hpp"

#include "notification/Helpers.hpp"
#include <shared/dateTime/DateTimeContainer.h>


using namespace dateTime;

const boost::posix_time::time_duration CDateTimeNotifier::_oneMinuteOffset = boost::posix_time::minutes(1);

CDateTimeNotifier::CDateTimeNotifier()
{
   //create the summary computing task
   _dateTimeTask = new Poco::Util::TimerTaskAdapter<CDateTimeNotifier>(*this, &dateTime::CDateTimeNotifier::taskRun);
}

CDateTimeNotifier::~CDateTimeNotifier()
{
   stop();
}

void CDateTimeNotifier::start()
{
   //iniitalize the current minute (with second=0 and millisecond=0)
   const auto now = boost::posix_time::microsec_clock::universal_time();
   _nextMinute = boost::posix_time::ptime(now.date(), boost::posix_time::hours(now.time_of_day().hours()) + boost::posix_time::minutes(now.time_of_day().minutes()));
   //schedule next minute
   _dateTimeTimer = boost::make_shared<Poco::Util::Timer>();
   scheduleOnNextMinute();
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
   _dateTimeTimer->schedule(_dateTimeTask, Poco::Timestamp::fromEpochTime(boost::posix_time::to_time_t(_nextMinute)));
}


void CDateTimeNotifier::taskRun(Poco::Util::TimerTask& task)
{
   //use try catch, to allow rescheduling in case of any problem
   try
   {
      //do the job
      boost::shared_ptr<shared::dateTime::CDateTimeContainer> notif(new shared::dateTime::CDateTimeContainer(_nextMinute));
      notification::CHelpers::postNotification(notif);

      if (!task.isCancelled())
      {
         //re-schedule next minute
         scheduleOnNextMinute();
      }
   }
   catch (...)
   {
      //re-schedule next minute
      scheduleOnNextMinute();
   }
}


void CDateTimeNotifier::stop()
{
   _dateTimeTimer.reset();
   if (_dateTimeTask)
      _dateTimeTask->cancel();
}
