#include "stdafx.h"
#include "BufferLoggerFactory.hpp"
#include "AsciiBufferLogger.h"
#include "BufferLogger.h"
#include <boost/smart_ptr/make_shared_object.hpp>

using namespace shared::communication;

boost::shared_ptr<IBufferLogger> shared::communication::CBufferLoggerFactory::makeAsciiBufferLogger(const std::string& logLevel)
{
   return boost::make_shared<CAsciiBufferLogger>(logLevel);
}

boost::shared_ptr<IBufferLogger> shared::communication::CBufferLoggerFactory::makeBufferLogger(const std::string& logLevel)
{
   return boost::make_shared<CBufferLogger>(logLevel);
}
