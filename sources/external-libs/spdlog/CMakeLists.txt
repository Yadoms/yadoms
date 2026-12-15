include(ExternalProject)

set(SPDLOG_ROOT ${CMAKE_BINARY_DIR}/external-libs/spdlog)

set(SPDLOG_BUILD_ARGS
   -DSPDLOG_BUILD_SHARED=OFF
   -DSPDLOG_BUILD_TESTS=OFF
   -DSPDLOG_BUILD_EXAMPLE=OFF
   -DSPDLOG_BUILD_BENCH=OFF
   -DSPDLOG_INSTALL=OFF
   -DSPDLOG_BUILD_PIC=ON
   -DSPDLOG_FMT_EXTERNAL=ON
   -DCMAKE_PREFIX_PATH=${FMT_INSTALL_DIR}
)
if(MSVC)
   list(APPEND SPDLOG_BUILD_ARGS "-DCMAKE_MSVC_RUNTIME_LIBRARY=${CMAKE_MSVC_RUNTIME_LIBRARY}")
else()
   list(APPEND SPDLOG_BUILD_ARGS -DCMAKE_POSITION_INDEPENDENT_CODE=ON)
endif()
if(CMAKE_TOOLCHAIN_FILE)
   list(APPEND SPDLOG_BUILD_ARGS -DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE})
endif()

ExternalProject_Add(spdlog_build
   DEPENDS        fmt_build
   GIT_REPOSITORY https://github.com/gabime/spdlog.git
   GIT_TAG        v1.15.3
   GIT_CONFIG     advice.detachedHead=false
   PREFIX         ${SPDLOG_ROOT}
   CMAKE_ARGS     ${SPDLOG_BUILD_ARGS}
   UPDATE_COMMAND ""
   INSTALL_COMMAND ""
)

set_property(TARGET spdlog_build PROPERTY FOLDER "External Libs")

ExternalProject_Get_Property(spdlog_build INSTALL_DIR)
set(SPDLOG_INCLUDE_DIR ${INSTALL_DIR}/src/spdlog_build/include PARENT_SCOPE)
if(WIN32)
   set(SPDLOG_LIBRARY ${INSTALL_DIR}/src/spdlog_build-build/$<CONFIG>/spdlog$<$<CONFIG:Debug>:d>.lib PARENT_SCOPE)
else()
   set(SPDLOG_LIBRARY ${INSTALL_DIR}/src/spdlog_build-build/lib/libspdlog.a PARENT_SCOPE)
endif()
