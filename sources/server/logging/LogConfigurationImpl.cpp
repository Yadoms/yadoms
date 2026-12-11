#include "stdafx.h"
#include "LogConfigurationImpl.h"
#include <shared/Log.h>

namespace logging
{
   CLogConfigurationImpl::CLogConfigurationImpl() = default;
   CLogConfigurationImpl::~CLogConfigurationImpl() = default;

   void CLogConfigurationImpl::configure(const std::string& logLevel,
                                         const boost::filesystem::path& logPath)
   {
      shared::CLog::configure(logLevel, (logPath / "yadoms.log").string(), true);
   }
} // namespace logging


