include(ExternalProject)

set(CLI11_ROOT ${CMAKE_BINARY_DIR}/external-libs/cli11)

ExternalProject_Add(cli11_build
   GIT_REPOSITORY    https://github.com/CLIUtils/CLI11.git
   GIT_TAG           v2.7.2
   GIT_CONFIG        advice.detachedHead=false
   PREFIX            ${CLI11_ROOT}
   CONFIGURE_COMMAND ""
   BUILD_COMMAND     ""
   INSTALL_COMMAND   ""
   UPDATE_COMMAND    ""
)

set_property(TARGET cli11_build PROPERTY FOLDER "External Libs")

ExternalProject_Get_Property(cli11_build INSTALL_DIR)
set(CLI11_INCLUDE_DIR ${INSTALL_DIR}/src/cli11_build/include PARENT_SCOPE)
