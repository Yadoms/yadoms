ADD_YADOMS_SOURCES(
   server/task/exportData/ExportData.h
   server/task/exportData/ExportData.cpp
)

ADD_SOURCES(TestExportData.cpp)

set(YADOMS_TESTS_SRC ${YADOMS_TESTS_SRC} PARENT_SCOPE)
