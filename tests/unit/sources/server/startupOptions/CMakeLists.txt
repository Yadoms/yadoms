
IF(NOT DISABLE_TEST_START_OPTIONS_LOADER)
   ADD_YADOMS_SOURCES(
      server/startupOptions/StartupOptions.h
      server/startupOptions/StartupOptions.cpp
      server/startupOptions/DatabaseEngine.h
      server/startupOptions/DatabaseEngine.cpp
      server/IniFile.h
      server/IniFile.cpp
      server/service/ServiceCommon.h
      server/service/ServiceCommon.cpp
      shared/shared/process/SoftwareStop.h
      shared/shared/process/SoftwareStop.cpp
   )

   IF(WIN32)
      ADD_YADOMS_SOURCES(
         server/service/windows/service/ServiceManager.h
         server/service/windows/service/ServiceManager.cpp
      )
   ELSEIF(APPLE)
      ADD_YADOMS_SOURCES(
         server/service/unix/UnixDaemon.h
         server/service/unix/UnixDaemon.cpp
         server/service/mac/service/ServiceManager.h
         server/service/mac/service/ServiceManager.cpp
      )
   ELSE()
      ADD_YADOMS_SOURCES(
         server/service/unix/UnixDaemon.h
         server/service/unix/UnixDaemon.cpp
         server/service/linux/service/ServiceManager.h
         server/service/linux/service/ServiceManager.cpp
      )
   ENDIF()

   ADD_SOURCES(
      TestLoader.cpp
      TestIniAndService.cpp
   )

ENDIF()
