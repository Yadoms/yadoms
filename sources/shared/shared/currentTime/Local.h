#pragma once
#include "ICurrentTime.h"

namespace shared::currentTime
{
   //--------------------------------------------------------------
   /// \brief	   The local time implementation of current time
   //--------------------------------------------------------------
   class Local final : public ICurrentTime
   {
   public:
      ~Local() override = default;

      Local() = default;
      Local(const Local&) = delete;
      Local(Local&&) = delete;
      Local& operator=(const Local&) = delete;
      Local& operator=(Local&&) = delete;

      // ICurrentTime Implementation
      boost::posix_time::ptime now() const override;
      // [END] ICurrentTime Implementation
   };
}
