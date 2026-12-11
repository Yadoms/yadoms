#include "stdafx.h"
#include "NoBufferLogger.h"

using namespace shared::communication;

void CNoBufferLogger::logReceived(const CByteBuffer&)
{
}

void CNoBufferLogger::logSent(const CByteBuffer&)
{
}

std::string shared::communication::CNoBufferLogger::msgToString(const CByteBuffer& data) const
{
   return std::string();
}
