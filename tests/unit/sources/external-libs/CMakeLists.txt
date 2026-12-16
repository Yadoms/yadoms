
add_subdirectory(../../../../sources/external-libs/zlib zlib)
set(ZLIB_INCLUDE_DIR ${ZLIB_INCLUDE_DIR} PARENT_SCOPE)
set(ZLIB_LIBRARY ${ZLIB_LIBRARY} PARENT_SCOPE)
if(WIN32)
   set(ZLIB_LIBRARY_DEBUG ${ZLIB_LIBRARY_DEBUG} PARENT_SCOPE)
   set(ZLIB_LIBRARY_RELEASE ${ZLIB_LIBRARY_RELEASE} PARENT_SCOPE)
endif()

add_subdirectory(../../../../sources/external-libs/libarchive libarchive)
set(LIBARCHIVE_INCLUDE_DIR ${LIBARCHIVE_INCLUDE_DIR} PARENT_SCOPE)
set(LIBARCHIVE_LIBRARY ${LIBARCHIVE_LIBRARY} PARENT_SCOPE)

add_subdirectory(../../../../sources/external-libs/fmt fmt)
set(FMT_INSTALL_DIR ${FMT_INSTALL_DIR} PARENT_SCOPE)
set(FMT_INCLUDE_DIR ${FMT_INCLUDE_DIR} PARENT_SCOPE)
set(FMT_LIBRARY ${FMT_LIBRARY} PARENT_SCOPE)

add_subdirectory(../../../../sources/external-libs/spdlog spdlog)
set(SPDLOG_INCLUDE_DIR ${SPDLOG_INCLUDE_DIR} PARENT_SCOPE)
set(SPDLOG_LIBRARY ${SPDLOG_LIBRARY} PARENT_SCOPE)

add_subdirectory(../../../../sources/external-libs/cli11 cli11)
set(CLI11_INCLUDE_DIR ${CLI11_INCLUDE_DIR} PARENT_SCOPE)


