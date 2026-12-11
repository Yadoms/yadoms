#include "stdafx.h"
#include "DateTimeNotifier.h"
#include <shared/Log.h>
#include <Poco/DateTimeFormatter.h>
#include <Poco/Timezone.h>
#include <Poco/LocalDateTime.h>
#include <Poco/Util/TimerTaskAdapter.h>
#include "notification/Helpers.hpp"

#include "notification/Helpers.hpp"
#include <shared/dateTime/DateTimeContainer.h>


using namespace dateTime;

Poco::Timespan CDateTimeNotifier::_oneMinuteOffset(0, 0, 1, 0, 0);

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
   Poco::DateTime now;
   _nextMinute = Poco::DateTime(now.year(), now.month(), now.day(), now.hour(), now.minute());
   //schedule next minute
   _dateTimeTimer = boost::make_shared<Poco::Util::Timer>();
   scheduleOnNextMinute();
}

void CDateTimeNotifier::scheduleOnNextMinute()
{
   //TOFIX : Some drift was noticed : event called too early or late

   //in case of system date/time change, then reset the nextMinute to match systemDateTime
   Poco::DateTime now;
   if (abs((now - _nextMinute).totalSeconds()) > 10)
      _nextMinute = Poco::DateTime(now.year(), now.month(), now.day(), now.hour(), now.minute());

   //reschedule the task
   _nextMinute += _oneMinuteOffset; //+1minute

   YADOMS_LOG(debug) << "DateTimeNotifier : schedule the task @" << Poco::DateTimeFormatter::format(
      Poco::LocalDateTime(_nextMinute), "%H:%M:%S.%i");
   _dateTimeTimer->schedule(_dateTimeTask, _nextMinute.timestamp());
}


void CDateTimeNotifier::taskRun(Poco::Util::TimerTask& task)
{
   //use try catch, to allow rescheduling in case of any problem
   try
   {
      //do the job
      const auto notificationTime = boost::posix_time::from_time_t(_nextMinute.timestamp().epochTime());
      boost::shared_ptr<shared::dateTime::CDateTimeContainer> notif(new shared::dateTime::CDateTimeContainer(notificationTime));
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
