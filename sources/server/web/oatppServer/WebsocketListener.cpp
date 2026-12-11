#include "stdafx.h"
#include "WebsocketListener.h"

#include "web/poco/ws/FrameFactory.h"

using namespace web::oatpp_server;

CWebsocketListener::CWebsocketListener(shared::event::CEventHandler& eventHandler,
                                       int onPongEventId,
                                       int onPingEventId,
                                       int onReceiveEventId)
   : _eventHandler(eventHandler),
     _onPongEventId(onPongEventId),
     _onPingEventId(onPingEventId),
     _onReceiveEventId(onReceiveEventId)
{
   YADOMS_LOG_CONFIGURE("Websocket listener")
}

void CWebsocketListener::onPing(const WebSocket& socket,
                                const oatpp::String& message)
{
   _eventHandler.postEvent(_onPingEventId);
}

void CWebsocketListener::onPong(const WebSocket& socket,
                                const oatpp::String& message)
{
   _eventHandler.postEvent(_onPongEventId);
}

void CWebsocketListener::onClose(const WebSocket& socket,
                                 v_uint16 code,
                                 const oatpp::String& message)
{
   YADOMS_LOG(debug) << "onClose, code = " << code;
}

void CWebsocketListener::readMessage(const WebSocket& socket,
                                     v_uint8 opcode,
                                     p_char8 data,
                                     oatpp::v_io_size size)
{
   if (size > 0)
   {
      // message frame received

      _messageBuffer.writeSimple(data, static_cast<v_buff_size>(size));
      return;
   }

   if (size == 0)
   {
      // message transfer finished

      const auto wholeMessage(*_messageBuffer.toString());
      _messageBuffer.setCurrentPosition(0);

      try
      {
         _eventHandler.postEvent<const std::string>(_onReceiveEventId,
                                                    wholeMessage);
      }
      catch (const std::exception&)
      {
         YADOMS_LOG(error) << "Error processing received message " << wholeMessage;
      }
   }
}
