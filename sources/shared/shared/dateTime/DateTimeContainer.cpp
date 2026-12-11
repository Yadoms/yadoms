#include "stdafx.h"
#include "DateTimeContainer.h"
#include <shared/currentTime/Provider.h>

namespace shared { namespace dateTime {

   CDateTimeContainer::CDateTimeContainer()
      :m_time(shared::currentTime::Provider().now())
   {
   }

   CDateTimeContainer::CDateTimeContainer(const boost::posix_time::ptime & time)
      :m_time(time)
   {
   }

   CDateTimeContainer::~CDateTimeContainer()
   {
   }

   boost::posix_time::ptime CDateTimeContainer::getBoostDateTime() const
   {
      return m_time;
   }


} } //namespace shared::dateTime