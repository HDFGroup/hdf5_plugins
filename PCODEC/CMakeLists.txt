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
cmake_minimum_required (VERSION 3.24)
project (H5PCODEC C)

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
#   1. A prebuilt cpcodec library plus cpcodec.h (set CPCODEC_ROOT). This is
#      the main supported route, and it is used whenever CPCODEC_ROOT is set.
#   2. With H5PL_ALLOW_EXTERNAL_SUPPORT=GIT, build it from the pcodec sources
#      with cargo through Corrosion (needs a Rust toolchain and the network).
#   TGZ is not supported, because the build would still download Corrosion and the
#   Rust crates.
#-----------------------------------------------------------------------------
set (CPCODEC_ROOT "" CACHE PATH "Install prefix of a prebuilt cpcodec (include/cpcodec.h and lib/)")
set (PCODEC_USE_EXTERNAL 0)
if (NOT CPCODEC_ROOT AND NOT DEFINED ENV{CPCODEC_ROOT})
  if (H5PL_ALLOW_EXTERNAL_SUPPORT MATCHES "GIT")
    set (PCODEC_USE_EXTERNAL 1)
  elseif (H5PL_ALLOW_EXTERNAL_SUPPORT MATCHES "TGZ")
    message (FATAL_ERROR "The ${H5PCODEC_PACKAGE_NAME} plugin can't be built with "
        "H5PL_ALLOW_EXTERNAL_SUPPORT=TGZ, because building pcodec needs network access. "
        "Set CPCODEC_ROOT to a prebuilt cpcodec, use H5PL_ALLOW_EXTERNAL_SUPPORT=GIT, "
        "or set ENABLE_PCODEC=OFF.")
  endif ()
endif ()

if (NOT PCODEC_USE_EXTERNAL)
  # The system libraries a Rust static library needs. These defaults come from
  #   cargo rustc --release -p cpcodec --crate-type staticlib -- --print native-static-libs
  # and can change with the Rust version, so they can be overridden.
  if (WIN32)
    set (CPCODEC_SYSTEM_LIBS_DEFAULT kernel32 ntdll userenv ws2_32 dbghelp bcrypt)
  elseif (APPLE)
    set (CPCODEC_SYSTEM_LIBS_DEFAULT iconv m)
  else ()
    set (CPCODEC_SYSTEM_LIBS_DEFAULT gcc_s util rt pthread m dl)
  endif ()
  set (CPCODEC_SYSTEM_LIBS "${CPCODEC_SYSTEM_LIBS_DEFAULT}" CACHE STRING
      "System libraries needed to link a static cpcodec")

  find_path (CPCODEC_INCLUDE_DIR cpcodec.h HINTS ${CPCODEC_ROOT} $ENV{CPCODEC_ROOT} PATH_SUFFIXES include)
  # The crate builds a static and a shared library; prefer the static one, so
  # that the plugin has no extra run-time dependency
  find_library (CPCODEC_LIBRARY
      NAMES ${CMAKE_STATIC_LIBRARY_PREFIX}cpcodec${CMAKE_STATIC_LIBRARY_SUFFIX} cpcodec cpcodec.dll
      HINTS ${CPCODEC_ROOT} $ENV{CPCODEC_ROOT}
      PATH_SUFFIXES lib
  )
  if (CPCODEC_INCLUDE_DIR AND CPCODEC_LIBRARY)
    set (PCODEC_FOUND 1)
    set (PCODEC_INCLUDE_DIRS ${CPCODEC_INCLUDE_DIR})
    set (PCODEC_LIBRARIES ${CPCODEC_LIBRARY})
    if (CPCODEC_LIBRARY MATCHES "(\\.so|\\.dylib|\\.tbd|\\.dll\\.lib|\\.dll\\.a)$")
      message (WARNING "Using the shared cpcodec library ${CPCODEC_LIBRARY}; "
          "it has to be installed wherever the ${H5PCODEC_PACKAGE_NAME} plugin is used")
    else ()
      list (APPEND PCODEC_LIBRARIES ${CPCODEC_SYSTEM_LIBS})
    endif ()
  else ()
    message (FATAL_ERROR "cpcodec (pcodec C library) is required for the ${H5PCODEC_PACKAGE_NAME} plugin; "
        "set CPCODEC_ROOT, or H5PL_ALLOW_EXTERNAL_SUPPORT=GIT to build it with cargo")
  endif ()
else ()
  EXTERNAL_PCODEC_LIBRARY ()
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
