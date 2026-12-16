
IF(NOT DISABLE_TEST_START_OPTIONS_LOADER)
   ADD_YADOMS_SOURCES(
      server/startupOptions/StartupOptions.h
      server/startupOptions/StartupOptions.cpp
      server/startupOptions/DatabaseEngine.h
      server/startupOptions/DatabaseEngine.cpp
   )

   ADD_SOURCES(TestLoader.cpp)

ENDIF()
