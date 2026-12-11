
IF(NOT DISABLE_TEST_SHARED_EVENT)
   ADD_YADOMS_SOURCES(
      shared/shared/dateTime/Helper.h
      shared/shared/dateTime/Helper.cpp
      shared/shared/dateTime/DateTimeContainer.h
      shared/shared/dateTime/DateTimeContainer.cpp)

   ADD_SOURCES(
      TestHelper.cpp
      TestDateTimeContainer.cpp)

ENDIF()
