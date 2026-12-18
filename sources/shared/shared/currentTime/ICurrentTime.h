#pragma once
#include <boost/date_time/posix_time/ptime.hpp>

namespace shared::currentTime
{
   //--------------------------------------------------------------
   /// \brief	   The current time provider interface
   //--------------------------------------------------------------
   class ICurrentTime
   {
   public:
      virtual ~ICurrentTime() = default;

      ICurrentTime() = default;
      ICurrentTime(const ICurrentTime&) = delete;
      ICurrentTime(ICurrentTime&&) = delete;
      ICurrentTime& operator=(const ICurrentTime&) = delete;
      ICurrentTime& operator=(ICurrentTime&&) = delete;

      //--------------------------------------------------------------
      /// \brief	   Get the current time
         /// \return    The current time
      //--------------------------------------------------------------
      virtual boost::posix_time::ptime now() const = 0;
   };
}
