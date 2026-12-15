#dd current directory tests
IF(NOT DISABLE_TEST_DATACONTAINER)
   ADD_YADOMS_SOURCES(
      shared/shared/DataContainer.h
      shared/shared/DataContainer.cpp
      shared/shared/Log.h
      shared/shared/Log.cpp
      shared/shared/logInternal/LogStreamEnhanced.h
      shared/shared/logInternal/LogStreamEnhanced.cpp
      shared/shared/process/CoutCerrConsoleLogChannel.h
      shared/shared/process/CoutCerrConsoleLogChannel.cpp
   )
   ADD_SOURCES(TestDataContainer.cpp)
   
ENDIF()

#dd current directory tests
IF(NOT DISABLE_TEST_SEMVER)
   ADD_YADOMS_SOURCES(
      shared/shared/versioning/SemVer.h
      shared/shared/versioning/SemVer.cpp
   )
   ADD_SOURCES(TestSemVer.cpp)
   
ENDIF()

# List subdirectories here
add_subdirectory(communication)
add_subdirectory(compression)
add_subdirectory(dateTime)
add_subdirectory(event)
add_subdirectory(http)
add_subdirectory(plugin)
add_subdirectory(process)
add_subdirectory(tools)



set (YADOMS_TESTS_SRC ${YADOMS_TESTS_SRC} PARENT_SCOPE)
