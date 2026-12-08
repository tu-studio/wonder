cmake_minimum_required(VERSION 3.16)
project(wonder LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(GNUInstallDirs)
include(CTest)
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

option(WONDER_BUILD_TWONDER "Build TWonder" ON)
option(WONDER_BUILD_CWONDER "Build CWonder" OFF)
option(WONDER_BUILD_JFWONDER "Build JFWonder" OFF)
option(WONDER_SYSTEMD "Enable systemd notifications when available" ON)
option(WONDER_VERSIONED_INSTALL "Install version-suffixed binaries and data" OFF)

execute_process(COMMAND git describe --dirty --always
  WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
  OUTPUT_VARIABLE WONDER_VERSION OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET)
if(NOT WONDER_VERSION)
  set(WONDER_VERSION "0.0.0")
endif()
set(PROJECT_VERSION "${WONDER_VERSION}")
message(STATUS "Building Wonder version ${PROJECT_VERSION}")

pkg_check_modules(XMLXX REQUIRED IMPORTED_TARGET libxml++-3.0)
pkg_check_modules(JACK REQUIRED IMPORTED_TARGET jack)
pkg_check_modules(LIBLO REQUIRED IMPORTED_TARGET liblo)
if(WONDER_BUILD_JFWONDER)
  pkg_check_modules(FMT REQUIRED IMPORTED_TARGET fmt)
endif()
if(WONDER_SYSTEMD)
  pkg_check_modules(SYSTEMD QUIET IMPORTED_TARGET libsystemd)
  if(NOT SYSTEMD_FOUND)
    message(STATUS "libsystemd not found; building without systemd support")
  endif()
endif()

set(WONDER_CONFIG_DIR "${CMAKE_INSTALL_FULL_SYSCONFDIR}/wonder")
set(WONDER_DATA_DIR "${CMAKE_INSTALL_FULL_DATADIR}/wonder")
configure_file(src/include/config.h.in "${CMAKE_CURRENT_BINARY_DIR}/generated/config.h" @ONLY)

set(WONDER_INCLUDE_DIRS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/include"
  "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(WONDER_LIBRARY_SOURCES
  src/lib/commandqueue.cpp src/lib/jackringbuffer.cpp src/lib/liblo_extended.cpp
  src/lib/oscin.cpp src/lib/project.cpp src/lib/rtcommandengine.cpp
  src/lib/speakersegment.cpp src/lib/timestamp.cpp src/lib/wonder_path.cpp)
add_library(wonder STATIC ${WONDER_LIBRARY_SOURCES})
target_include_directories(wonder PUBLIC ${WONDER_INCLUDE_DIRS})
target_compile_features(wonder PUBLIC cxx_std_17)
target_link_libraries(wonder PUBLIC PkgConfig::XMLXX PkgConfig::JACK PkgConfig::LIBLO Threads::Threads)

set(WONDER_INSTALL_SUFFIX "")
if(WONDER_VERSIONED_INSTALL)
  set(WONDER_INSTALL_SUFFIX "-${PROJECT_VERSION}")
endif()

function(wonder_program target output)
  add_executable(${target} ${ARGN})
  target_include_directories(${target} PRIVATE ${WONDER_INCLUDE_DIRS})
  target_compile_features(${target} PRIVATE cxx_std_17)
  target_link_libraries(${target} PRIVATE wonder)
  set_target_properties(${target} PROPERTIES OUTPUT_NAME "${output}${WONDER_INSTALL_SUFFIX}")
  install(TARGETS ${target} RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
  if(WONDER_VERSIONED_INSTALL)
    install(CODE "execute_process(COMMAND \"${CMAKE_COMMAND}\" -E create_symlink \"${output}${WONDER_INSTALL_SUFFIX}\" \"\$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/${output}\")")
  endif()
  if(SYSTEMD_FOUND AND WONDER_SYSTEMD)
    target_compile_definitions(${target} PRIVATE WONDER_SYSTEMD)
    target_link_libraries(${target} PRIVATE PkgConfig::SYSTEMD)
  endif()
endfunction()

if(WONDER_BUILD_TWONDER)
  wonder_program(twonder twonder src/twonder/angle.cpp src/twonder/delaycoeff.cpp
    src/twonder/delayline.cpp src/twonder/source.cpp src/twonder/speaker.cpp
    src/twonder/twonder.cpp src/twonder/twonder_config.cpp)
endif()
if(WONDER_BUILD_CWONDER)
  wonder_program(cwonder cwonder src/cwonder/cwonder.cpp src/cwonder/cwonder_config.cpp
    src/cwonder/events.cpp src/cwonder/main.cpp src/cwonder/oscinctrl.cpp
    src/cwonder/oscping.cpp src/cwonder/oscstream.cpp)
endif()
if(WONDER_BUILD_JFWONDER)
  wonder_program(jfwonder jfwonder src/jfwonder/jfwonder.cpp src/jfwonder/jfwonder_config.cpp)
  target_link_libraries(jfwonder PRIVATE PkgConfig::FMT)
endif()

set(WONDER_DATA_SUBDIR "wonder${WONDER_INSTALL_SUFFIX}")
if(WONDER_BUILD_TWONDER)
  install(PROGRAMS scripts/start_twonder.sh scripts/start_single_twonder.sh DESTINATION "${CMAKE_INSTALL_DATADIR}/${WONDER_DATA_SUBDIR}/scripts")
  install(FILES dtd/twonder_config.dtd dtd/twonder_speakerarray.dtd DESTINATION "${CMAKE_INSTALL_DATADIR}/${WONDER_DATA_SUBDIR}/dtd")
endif()
if(WONDER_BUILD_CWONDER)
  install(FILES dtd/cwonder_config.dtd DESTINATION "${CMAKE_INSTALL_DATADIR}/${WONDER_DATA_SUBDIR}/dtd")
endif()

if(WONDER_VERSIONED_INSTALL)
  install(CODE "execute_process(COMMAND \"${CMAKE_COMMAND}\" -E create_symlink \"${WONDER_DATA_SUBDIR}\" \"\$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATADIR}/wonder\")")
endif()

if(SYSTEMD_FOUND AND WONDER_SYSTEMD AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(share_dir "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATADIR}/wonder")
  set(bin_dir "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}")
  foreach(service twonder.service twonder@.service cwonder.service)
    configure_file("systemd/${service}.in" "${CMAKE_CURRENT_BINARY_DIR}/${service}" @ONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${service}" DESTINATION "/etc/systemd/user")
  endforeach()
endif()
