#
# Copyright by The HDF Group.
# All rights reserved.
#
# This file is part of the HDF5 filter plugins. The full copyright notice,
# including terms governing use, modification, and redistribution, is
# contained in the COPYING file at the root of the source code distribution
# tree, or in https://www.hdfgroup.org/licenses.
#
# Pcodec (pco) filter plugin. Pcodec is written in Rust; this plugin links the
# static library built from the `cpcodec` crate (pco_c/ in the pcodec repo).
#
cmake_minimum_required (VERSION 3.18)
project (H5PCODEC C)

if (POLICY CMP0074)
  cmake_policy (SET CMP0074 NEW)
endif ()
if (POLICY CMP0083)
  cmake_policy (SET CMP0083 NEW)
endif ()
if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.24.0")
  cmake_policy (SET CMP0135 NEW)
endif ()

if (NOT H5PL_RESOURCES_DIR)
  include (${H5PCODEC_SOURCE_DIR}/config/cmake/HDFMacros.cmake)
  include (${H5PCODEC_SOURCE_DIR}/config/cmake/HDFPluginMacros.cmake)
  include (${H5PCODEC_SOURCE_DIR}/config/CacheURLs.cmake)

  SET_HDF_BUILD_TYPE()
endif ()
BASIC_SETTINGS (H5${PCODEC_PACKAGE_NAME})

set (H5PCODEC_VERS_MAJOR 0)
set (H5PCODEC_VERS_MINOR 1)
set (H5PCODEC_VERS_RELEASE 0)
set (H5PCODEC_SOVERS_MAJOR 1)
set (H5PCODEC_SOVERS_MINOR 0)
set (H5PCODEC_SOVERS_INTERFACE 1)
set (H5PCODEC_SOVERS_RELEASE 0)
math (EXPR H5PCODEC_SOVERS_MAJOR ${H5PCODEC_SOVERS_INTERFACE}-${H5PCODEC_SOVERS_RELEASE})
set (H5PCODEC_PACKAGE_VERSION "${H5PCODEC_VERS_MAJOR}.${H5PCODEC_VERS_MINOR}.${H5PCODEC_VERS_RELEASE}")
set (H5PCODEC_PACKAGE_VERSION_STRING "${H5PCODEC_PACKAGE_VERSION}")
set (H5PCODEC_PACKAGE_VERSION_MAJOR "${H5PCODEC_VERS_MAJOR}")
set (H5PCODEC_PACKAGE_VERSION_MINOR "${H5PCODEC_VERS_MINOR}")
set (H5PCODEC_PACKAGE_STRING "${H5PCODEC_PACKAGE_NAME} ${H5PCODEC_PACKAGE_VERSION}")
set (H5PCODEC_PACKAGE_TARNAME "${H5PCODEC_PACKAGE_NAME}{HDF_PACKAGE_EXT}")
set (H5PCODEC_PACKAGE_URL "http://www.hdfgroup.org")
set (H5PCODEC_PACKAGE_BUGREPORT "help@hdfgroup.org")
set (H5PCODEC_PACKAGE_SOVERSION "${H5PCODEC_SOVERS_MAJOR}.${H5PCODEC_SOVERS_RELEASE}.${H5PCODEC_SOVERS_MINOR}")
set (H5PCODEC_PACKAGE_SOVERSION_MAJOR "${H5PCODEC_SOVERS_MAJOR}")
message (STATUS "Configuring for pcodec HDF5 Plugin version: " ${H5PCODEC_PACKAGE_STRING})

include (${H5PCODEC_RESOURCES_DIR}/H5PCODECMacros.cmake)

include (${H5PCODEC_RESOURCES_DIR}/ConfigureChecks.cmake)

HDF5_SUPPORT (TRUE)
message (STATUS "H5PCODEC link libs: ${H5PL_LINK_LIBS}")

include (ExternalProject)
set (H5PL_ALLOW_EXTERNAL_SUPPORT "NO" CACHE STRING "Allow External Library Building (NO GIT TGZ)")
set_property (CACHE H5PL_ALLOW_EXTERNAL_SUPPORT PROPERTY STRINGS NO GIT TGZ)

#-----------------------------------------------------------------------------
# Pcodec C library (cpcodec)
#   1. A prebuilt libcpcodec plus cpcodec.h (set CPCODEC_ROOT), or
#   2. with H5PL_ALLOW_EXTERNAL_SUPPORT=GIT/TGZ, build it from the pcodec
#      sources with cargo through Corrosion (needs a Rust toolchain).
#-----------------------------------------------------------------------------
set (PCODEC_USE_EXTERNAL 0)
if (H5PL_ALLOW_EXTERNAL_SUPPORT MATCHES "GIT" OR H5PL_ALLOW_EXTERNAL_SUPPORT MATCHES "TGZ")
  set (PCODEC_USE_EXTERNAL 1)
  if (H5PL_ALLOW_EXTERNAL_SUPPORT MATCHES "GIT")
    set (PCODEC_URL ${PCODEC_GIT_URL})
    set (PCODEC_BRANCH ${PCODEC_GIT_BRANCH})
  else ()
    if (NOT H5PL_COMP_TGZPATH)
      set (H5PL_COMP_TGZPATH ${H5PCODEC_SOURCE_DIR})
    endif ()
    set (PCODEC_URL ${H5PL_COMP_TGZPATH}/${PCODEC_TGZ_NAME})
  endif ()
endif ()

if (NOT PCODEC_USE_EXTERNAL)
  find_path (CPCODEC_INCLUDE_DIR cpcodec.h HINTS ${CPCODEC_ROOT} $ENV{CPCODEC_ROOT} PATH_SUFFIXES include)
  find_library (CPCODEC_LIBRARY NAMES cpcodec libcpcodec HINTS ${CPCODEC_ROOT} $ENV{CPCODEC_ROOT} PATH_SUFFIXES lib)
  if (CPCODEC_INCLUDE_DIR AND CPCODEC_LIBRARY)
    set (PCODEC_FOUND 1)
    set (PCODEC_INCLUDE_DIRS ${CPCODEC_INCLUDE_DIR})
    set (PCODEC_LIBRARIES ${CPCODEC_LIBRARY})
    if (CPCODEC_LIBRARY MATCHES "\\.a$|\\.lib$")
      # A Rust staticlib needs the platform's runtime libraries
      if (WIN32)
        list (APPEND PCODEC_LIBRARIES ws2_32 userenv ntdll bcrypt)
      elseif (APPLE)
        list (APPEND PCODEC_LIBRARIES "-framework CoreFoundation" iconv)
      else ()
        list (APPEND PCODEC_LIBRARIES pthread dl m)
      endif ()
    endif ()
  else ()
    message (FATAL_ERROR "cpcodec (pcodec C library) is required for the ${H5PCODEC_PACKAGE_NAME} plugin; "
        "set CPCODEC_ROOT, or H5PL_ALLOW_EXTERNAL_SUPPORT=GIT to build it with cargo")
  endif ()
else ()
  EXTERNAL_PCODEC_LIBRARY (${H5PL_ALLOW_EXTERNAL_SUPPORT})
endif ()
message (STATUS "pcodec found: INC=${PCODEC_INCLUDE_DIRS} LIBS=${PCODEC_LIBRARIES}")
set (H5PL_LINK_LIBS ${H5PL_LINK_LIBS} ${PCODEC_LIBRARIES})

option (H5PL_BUILD_TESTING "Build h5pcodec Unit Testing" OFF)
if (H5PL_BUILD_TESTING)
  set (DART_TESTING_TIMEOUT 1200 CACHE STRING
       "Timeout in seconds for each test (default 1200=20minutes)")
  enable_testing ()
  include (CTest)
  include (${PROJECT_SOURCE_DIR}/CTestConfig.cmake)
  configure_file (${${PLUGIN_PACKAGE_NAME}_RESOURCES_DIR}/CTestCustom.cmake ${PROJECT_BINARY_DIR}/CTestCustom.ctest @ONLY)
endif ()

add_subdirectory (src)

option (H5PL_BUILD_EXAMPLES "Build h5pcodec Examples" OFF)
if (H5PL_BUILD_EXAMPLES)
  add_subdirectory (example)
endif ()

INSTALL_SUPPORT (H5PCODEC)
