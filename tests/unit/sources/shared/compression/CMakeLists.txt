ADD_YADOMS_SOURCES(
   shared/shared/compression/Extract.h
   shared/shared/compression/Extract.cpp
)

ADD_SOURCES(TestExtract.cpp)

set(YADOMS_TESTS_SRC ${YADOMS_TESTS_SRC} PARENT_SCOPE)
