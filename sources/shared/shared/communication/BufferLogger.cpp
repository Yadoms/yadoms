#include "stdafx.h"
#include <iomanip>
#include <ios>
#include <sstream>
#include "BufferLogger.h"
#include "BufferLoggerHelper.h"

using namespace shared::communication;

CBufferLogger::CBufferLogger(const std::string& logLevel)
   : _logLevel(CBufferLoggerHelper::fromLoglevelString(logLevel))
{
}

CBufferLogger::~CBufferLogger()
{
}

void CBufferLogger::logReceived(const shared::communication::CByteBuffer& data)
{
   CBufferLoggerHelper::log(_logLevel,
                            "Yadoms <<< " + msgToString(data));
}

void CBufferLogger::logSent(const CByteBuffer& data)
{
   CBufferLoggerHelper::log(_logLevel,
                            "Yadoms >>> " + msgToString(data));
}

std::string CBufferLogger::msgToString(const CByteBuffer& data) const
{
   if (data.size() == 0)
      return std::string();

   auto nbDigits = sizeof(data[0]) * 2;
   std::ostringstream ss;
   for (size_t idx = 0; idx < data.size(); ++idx)
      ss << std::setfill('0') << std::setw(nbDigits) << std::hex << static_cast<int>(data[idx]) << " ";

   return ss.str();
}
