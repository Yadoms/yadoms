#include "stdafx.h"
#include "EOFReceiveBufferHandler.h"


using namespace shared::communication;

CEOFReceiveBufferHandler::CEOFReceiveBufferHandler(event::CEventHandler& receiveDataEventHandler,
                                                   int receiveDataEventId,
                                                   char eofCharacter)
   : _receiveDataEventHandler(receiveDataEventHandler),
   _receiveDataEventId(receiveDataEventId),
   _eofCharacter(eofCharacter)
{
}

CEOFReceiveBufferHandler::~CEOFReceiveBufferHandler()
{
}

void CEOFReceiveBufferHandler::push(const CByteBuffer& buffer)
{
   boost::lock_guard<boost::recursive_mutex> lock(_contentMutex);
   for (size_t idx = 0; idx < buffer.size(); ++idx)
   {
      auto receivedByte = buffer[idx];
      _content.push_back(receivedByte);
      if (receivedByte == _eofCharacter)
         notifyEventHandler(popNextMessage());
   }
}

void CEOFReceiveBufferHandler::flush()
{
   boost::lock_guard<boost::recursive_mutex> lock(_contentMutex);
   _content.clear();
}

boost::shared_ptr<const CByteBuffer> CEOFReceiveBufferHandler::popNextMessage()
{
   boost::lock_guard<boost::recursive_mutex> lock(_contentMutex);
   auto extractedMessage(boost::make_shared<CByteBuffer>(_content.size()));
   for (size_t idx = 0; idx < _content.size(); ++idx)
      (*extractedMessage)[idx] = _content[idx];

   _content.clear();

   return extractedMessage;
}

void CEOFReceiveBufferHandler::notifyEventHandler(boost::shared_ptr<const CByteBuffer> buffer) const
{
   _receiveDataEventHandler.postEvent<const CByteBuffer>(_receiveDataEventId, *buffer);
}
