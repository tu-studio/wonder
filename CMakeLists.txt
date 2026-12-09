cmake_minimum_required(VERSION 3.16)
project(twonder LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Homebrew's llvm formula suggests LDFLAGS that link against its own libc++/libunwind.
# The Homebrew libraries used here (yaml-cpp, libxml++, ...) are built against the
# system libc++, and mixing both runtimes breaks exception handling (exceptions thrown
# by yaml-cpp become uncaught). Strip those flags, keep everything else from LDFLAGS.
if(APPLE)
  string(REGEX REPLACE "-L[^ ]*/(opt|Cellar)/llvm[^ ]*|-lunwind" ""
    _wonder_ldflags "${CMAKE_EXE_LINKER_FLAGS}")
  string(REGEX REPLACE " +" " " _wonder_ldflags "${_wonder_ldflags}")
  string(STRIP "${_wonder_ldflags}" _wonder_ldflags)
  if(NOT _wonder_ldflags STREQUAL CMAKE_EXE_LINKER_FLAGS)
    message(STATUS "Ignoring Homebrew LLVM libc++/libunwind flags from LDFLAGS")
    set(CMAKE_EXE_LINKER_FLAGS "${_wonder_ldflags}")
  endif()
endif()

include(GNUInstallDirs)
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

option(WONDER_SYSTEMD "Enable systemd notifications when available" ON)
option(WONDER_VERSIONED_INSTALL "Install version-suffixed binaries and data" OFF)

execute_process(COMMAND git describe --dirty --always
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
  OUTPUT_VARIABLE WONDER_VERSION OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET)
if(NOT WONDER_VERSION)
  set(WONDER_VERSION "0.0.0")
endif()
message(STATUS "Building TWonder version ${WONDER_VERSION}")

pkg_check_modules(XMLXX REQUIRED IMPORTED_TARGET libxml++-2.6)
pkg_check_modules(JACK REQUIRED IMPORTED_TARGET jack)
pkg_check_modules(LIBLO REQUIRED IMPORTED_TARGET liblo)
pkg_check_modules(YAMLCPP REQUIRED IMPORTED_TARGET yaml-cpp)
if(WONDER_SYSTEMD)
  pkg_check_modules(SYSTEMD QUIET IMPORTED_TARGET libsystemd)
  if(NOT SYSTEMD_FOUND)
    message(STATUS "libsystemd not found; building without systemd support")
  endif()
endif()

set(WONDER_INSTALL_SUFFIX "")
if(WONDER_VERSIONED_INSTALL)
  set(WONDER_INSTALL_SUFFIX "-${WONDER_VERSION}")
endif()
set(WONDER_DATA_SUBDIR "wonder${WONDER_INSTALL_SUFFIX}")

set(WONDER_CONFIG_DIR "${CMAKE_INSTALL_FULL_SYSCONFDIR}/wonder")
set(WONDER_DATA_DIR "${CMAKE_INSTALL_FULL_DATADIR}/wonder")
configure_file(src/include/config.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/config.h" @ONLY)

add_executable(twonder
  src/lib/commandqueue.cpp
  src/lib/jackringbuffer.cpp
  src/lib/oscin.cpp
  src/lib/rtcommandengine.cpp
  src/lib/speakersegment.cpp
  src/lib/timestamp.cpp
  src/lib/wonder_path.cpp
  src/twonder/angle.cpp
  src/twonder/delaycoeff.cpp
  src/twonder/delayline.cpp
  src/twonder/source.cpp
  src/twonder/speaker.cpp
  src/twonder/twonder.cpp
  src/twonder/twonder_config.cpp)
target_include_directories(twonder PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src/include"
  "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_features(twonder PRIVATE cxx_std_17)
target_link_libraries(twonder PRIVATE PkgConfig::XMLXX PkgConfig::JACK PkgConfig::LIBLO PkgConfig::YAMLCPP Threads::Threads)
set_target_properties(twonder PROPERTIES OUTPUT_NAME "twonder${WONDER_INSTALL_SUFFIX}")
if(SYSTEMD_FOUND AND WONDER_SYSTEMD)
  target_compile_definitions(twonder PRIVATE WONDER_SYSTEMD)
  target_link_libraries(twonder PRIVATE PkgConfig::SYSTEMD)
endif()

install(TARGETS twonder RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(PROGRAMS scripts/start_twonder.sh scripts/start_single_twonder.sh
  DESTINATION "${CMAKE_INSTALL_DATADIR}/${WONDER_DATA_SUBDIR}/scripts")
install(FILES dtd/twonder_config.dtd dtd/twonder_speakerarray.dtd
  DESTINATION "${CMAKE_INSTALL_DATADIR}/${WONDER_DATA_SUBDIR}/dtd")

if(WONDER_VERSIONED_INSTALL)
  install(CODE "execute_process(COMMAND \"${CMAKE_COMMAND}\" -E create_symlink \"twonder${WONDER_INSTALL_SUFFIX}\" \"\$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/twonder\")")
  install(CODE "execute_process(COMMAND \"${CMAKE_COMMAND}\" -E create_symlink \"${WONDER_DATA_SUBDIR}\" \"\$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATADIR}/wonder\")")
endif()

if(SYSTEMD_FOUND AND WONDER_SYSTEMD AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(share_dir "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATADIR}/wonder")
  foreach(service twonder.service twonder@.service)
    configure_file("systemd/${service}.in" "${CMAKE_CURRENT_BINARY_DIR}/${service}" @ONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${service}" DESTINATION "/etc/systemd/user")
  endforeach()
endif()
