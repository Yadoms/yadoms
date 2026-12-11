#include "stdafx.h"
#include <boost/test/unit_test.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>

#include "../../../../../sources/shared/shared/dateTime/DateTimeContainer.h"

BOOST_AUTO_TEST_SUITE(TestDateTimeContainer)

BOOST_AUTO_TEST_CASE(KeepPtimeValue)
{
   const auto value = boost::posix_time::time_from_string("2024-05-06 07:08:09.123456");
   const shared::dateTime::CDateTimeContainer container(value);

   BOOST_CHECK_EQUAL(container.getBoostDateTime(), value);
}

BOOST_AUTO_TEST_SUITE_END()
