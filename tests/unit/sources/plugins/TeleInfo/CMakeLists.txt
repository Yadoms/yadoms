IF(NOT DISABLE_TEST_PLUGIN_TELEINFO)

   SET(YADOMS_SOURCES
      shared/shared/event/EventHandler.hpp
      shared/shared/communication/Buffer.hpp
      shared/shared/communication/IReceiveBufferHandler.h
      shared/shared/communication/AsyncSerialPort.h
      shared/shared/communication/AsyncSerialPort.cpp
      shared/shared/communication/AsyncPortConnectionNotification.h
      shared/shared/communication/AsyncPortConnectionNotification.cpp
      shared/shared/communication/AsciiBufferLogger.h
      shared/shared/communication/AsciiBufferLogger.cpp
      shared/shared/communication/BufferLogger.h
      shared/shared/communication/BufferLogger.cpp
      shared/shared/communication/BufferLoggerFactory.hpp
      shared/shared/communication/BufferLoggerFactory.cpp
      shared/shared/communication/BufferLoggerHelper.h
      shared/shared/communication/BufferLoggerHelper.cpp
   )

   SET(YADOMS_SOURCES ${YADOMS_SOURCES}
      plugins/TeleInfo/TeleInfoReceiveBufferHandler.h
      plugins/TeleInfo/TeleInfoReceiveBufferHandler.cpp
      plugins/TeleInfo/Decoder.h
   )

   IF (WIN32)
      set(YADOMS_SOURCES ${YADOMS_SOURCES}
	      # Add Windows sources
         plugins/TeleInfo/Windows/FT2xxSerialPort.h
         plugins/TeleInfo/Windows/TeleInfoFactory.h
         plugins/TeleInfo/Windows/TeleInfoFactory.cpp          
	   )
      
      set(YADOMS_SOURCES ${YADOMS_SOURCES} 
         shared/Windows/shared/SerialPortHelper.h
         shared/Windows/shared/SerialPortHelper.cpp
      )
      
      ADD_YADOMS_INCL_DIR(
         ${YADOMS_PATH}/plugins/TeleInfo/Windows
         ${PROJECT_SOURCE_DIR}/plugins/TeleInfo/Windows
      )
      
	   source_group(Windows Windows/*.*)
   ELSEIF (UNIX)
      set(YADOMS_SOURCES ${YADOMS_SOURCES}
	      # Add Common Linux and RaspberryPI sources
         plugins/TeleInfo/Linux/TeleInfoFactory.h
         plugins/TeleInfo/Linux/TeleInfoFactory.cpp     
	   )
      source_group(Linux Linux/*.*)

      set(YADOMS_SOURCES ${YADOMS_SOURCES} 
         shared/linux/shared/SerialPortHelper.h
         shared/linux/shared/SerialPortHelper.cpp
      )      

      ADD_YADOMS_INCL_DIR(
         ${YADOMS_PATH}/plugins/TeleInfo/Linux
         ${PROJECT_SOURCE_DIR}/plugins/TeleInfo/Linux
      )
   ENDIF()

   ADD_YADOMS_SOURCES(${YADOMS_SOURCES})
   
   ADD_SOURCES(
      TestTeleInfoReceiveBufferHandler.cpp
      TestTeleInfoFactory.cpp
      DecoderMock.cpp
   )
   
   IF (WIN32)
      ADD_SOURCES(
         FT2xxSerialPort.cpp
         Windows/TeleInfoConfigurationMock.cpp
         Windows/TeleInfoConfigurationMock.h
      )
      source_group(Windows Windows/*.*)
   ELSEIF (UNIX)
      ADD_SOURCES(
         Linux/TeleInfoConfigurationMock.cpp
         Linux/TeleInfoConfigurationMock.h
      )
      source_group(Linux Linux/*.*)
   ENDIF()   
ENDIF()
