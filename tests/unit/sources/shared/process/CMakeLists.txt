IF(NOT DISABLE_TEST_PROCESS)
   ADD_YADOMS_SOURCES(
	  shared/shared/process/IProcess.h
	  shared/shared/process/IProcessObserver.h
	  shared/shared/process/ICommandLine.h
	  shared/shared/process/IExternalProcessLogger.h
	  shared/shared/process/NativeExecutableCommandLine.h
	  shared/shared/process/NativeExecutableCommandLine.cpp
	  shared/shared/process/Process.h
	  shared/shared/process/Process.cpp)

   ADD_SOURCES(TestProcess.cpp)
ENDIF()
