#
# Copyright by The HDF Group.
# All rights reserved.
#
# This file is part of HDF5.  The full HDF5 copyright notice, including
# terms governing use, modification, and redistribution, is contained in
# the COPYING file, which can be found at the root of the source code
# distribution tree, or in https://www.hdfgroup.org/licenses.
# If you do not have access to either file, you may request a copy from
# help@hdfgroup.org.
#
cmake_minimum_required (VERSION 3.18)
project (H5BLOSC2_SRC C)

#-----------------------------------------------------------------------------
# Apply Definitions to compiler in this directory and below
#-----------------------------------------------------------------------------
add_definitions (${HDF5_EXTRA_C_FLAGS})

#-----------------------------------------------------------------------------
# The filter comes from the upstream Blosc/HDF5-Blosc2 repository, included as
# a git subtree in ../HDF5-Blosc2 (see ../UPDATING_BLOSC2_SUBTREE.md), and is
# built by its own CMakeLists.txt. Hand it the HDF5 and C-Blosc2 that this
# project already configured so it does not look for or download its own.
#-----------------------------------------------------------------------------
if (NOT TARGET HDF5::HDF5)
  add_library (HDF5::HDF5 INTERFACE IMPORTED)
  target_include_directories (HDF5::HDF5 INTERFACE ${H5PL_HDF5_INCLUDE_DIRS})
  target_link_libraries (HDF5::HDF5 INTERFACE ${H5PL_HDF5_LINK_LIBS})
endif ()
if (NOT TARGET Blosc2::blosc2 AND NOT TARGET Blosc2::blosc2_shared AND NOT TARGET Blosc2::blosc2_static)
  # C-Blosc2 found by the legacy FindBLOSC2 module, which makes no targets
  add_library (Blosc2::blosc2 INTERFACE IMPORTED)
  target_include_directories (Blosc2::blosc2 INTERFACE ${BLOSC2_INCLUDE_DIRS})
  target_link_libraries (Blosc2::blosc2 INTERFACE ${BLOSC2_LIBRARIES})
endif ()

if (DISABLE_H5BLOSC2_ENCODER)
  message (WARNING "DISABLE_H5BLOSC2_ENCODER has no effect: the upstream Blosc/HDF5-Blosc2 filter always includes the encoder")
endif ()

set (BUILD_PLUGIN ON)
set (BLOSC2_HDF5_INSTALL OFF)
add_subdirectory (${H5BLOSC2_SRC_SOURCE_DIR}/../HDF5-Blosc2 ${H5BLOSC2_SRC_BINARY_DIR}/HDF5-Blosc2 EXCLUDE_FROM_ALL)

set (H5BLOSC2_LIB_TARGET blosc2_plugin_shared)
set_target_properties (${H5BLOSC2_LIB_TARGET} PROPERTIES
    EXPORT_NAME ${H5BLOSC2_LIB_NAME}
    SUFFIX "${CMAKE_SHARED_MODULE_SUFFIX}"
)
set_global_variable (H5BLOSC2_LIBRARIES_TO_EXPORT ${H5BLOSC2_LIB_TARGET})
HDF_SET_LIB_VERSIONS ("H5BLOSC2" ${H5BLOSC2_LIB_TARGET} ${H5BLOSC2_LIB_NAME} MODULE)

if (H5PL_BUILD_TESTING)
  #-----------------------------------------------------------------------------
  # Copy plugin library to a plugins folder
  #-----------------------------------------------------------------------------
  file (MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/plugins")
  add_custom_target (${H5BLOSC2_LIB_NAME}_plugin_copy ALL
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:${H5BLOSC2_LIB_TARGET}>"
        "${CMAKE_BINARY_DIR}/plugins/$<TARGET_FILE_NAME:${H5BLOSC2_LIB_TARGET}>"
      DEPENDS ${H5BLOSC2_LIB_TARGET}
  )
else ()
  add_custom_target (${H5BLOSC2_LIB_NAME}_plugin ALL DEPENDS ${H5BLOSC2_LIB_TARGET})
endif ()

#-----------------------------------------------------------------------------
# The upstream HDF5-Blosc2 licenses ask binary redistributions to carry their notices
#-----------------------------------------------------------------------------
install (
    FILES
        ${H5BLOSC2_SRC_SOURCE_DIR}/../HDF5-Blosc2/LICENSE.txt
        ${H5BLOSC2_SRC_SOURCE_DIR}/../HDF5-Blosc2/LICENSES/BLOSC.txt
        ${H5BLOSC2_SRC_SOURCE_DIR}/../HDF5-Blosc2/LICENSES/H5PY.txt
    DESTINATION ${H5BLOSC2_INSTALL_DOC_DIR}/BLOSC2
    COMPONENT libraries
)

#-----------------------------------------------------------------------------
# Add Target(s) to CMake Install for import into other projects
#-----------------------------------------------------------------------------
if (H5BLOSC2_EXPORTED_TARGETS)
  install (
      TARGETS
          ${H5BLOSC2_LIB_TARGET}
      EXPORT
          ${H5BLOSC2_EXPORTED_TARGETS}
      LIBRARY DESTINATION ${H5BLOSC2_INSTALL_LIB_DIR} COMPONENT libraries
      ARCHIVE DESTINATION ${H5BLOSC2_INSTALL_LIB_DIR} COMPONENT libraries
      RUNTIME DESTINATION ${H5BLOSC2_INSTALL_BIN_DIR} COMPONENT libraries
  )
endif ()
