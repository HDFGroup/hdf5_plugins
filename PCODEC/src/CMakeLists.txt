cmake_minimum_required (VERSION 3.24)
project (H5PCODEC_SRC C)

add_definitions (${HDF5_EXTRA_C_FLAGS})

set (H5PCODEC_INCLUDE_DIRS ${H5PCODEC_INCLUDE_DIRS}
    ${H5PL_HDF5_INCLUDE_DIRS} ${H5PCODEC_BINARY_DIR}
    ${H5PCODEC_SRC_SOURCE_DIR}
    ${PCODEC_INCLUDE_DIRS}
)

add_library (${H5PCODEC_LIB_TARGET} MODULE ${H5PCODEC_SRC_SOURCE_DIR}/H5Zpcodec.c)
if (DISABLE_H5PCODEC_ENCODER)
  set_target_properties (${H5PCODEC_LIB_TARGET} PROPERTIES COMPILE_DEFINITIONS "FILTER_DECODE_ONLY")
endif ()
target_include_directories (${H5PCODEC_LIB_TARGET} PRIVATE ${H5PCODEC_INCLUDE_DIRS})
target_link_libraries (${H5PCODEC_LIB_TARGET} PRIVATE ${H5PL_LINK_LIBS})
if (UNIX AND NOT APPLE)
  # Keep the symbols of the static cpcodec library and the Rust runtime private,
  # so the plugin exports only H5PLget_plugin_type and H5PLget_plugin_info
  target_link_options (${H5PCODEC_LIB_TARGET} PRIVATE "LINKER:--exclude-libs,ALL")
elseif (APPLE)
  # The macOS linker has no --exclude-libs; list the exported symbols instead
  target_link_options (${H5PCODEC_LIB_TARGET} PRIVATE
      "LINKER:-exported_symbols_list,${H5PCODEC_SRC_SOURCE_DIR}/H5Zpcodec.exp")
  set_target_properties (${H5PCODEC_LIB_TARGET} PROPERTIES
      LINK_DEPENDS "${H5PCODEC_SRC_SOURCE_DIR}/H5Zpcodec.exp")
endif ()
set_global_variable (H5PCODEC_LIBRARIES_TO_EXPORT ${H5PCODEC_LIB_TARGET})
HDF_SET_LIB_VERSIONS ("H5PCODEC" ${H5PCODEC_LIB_TARGET} ${H5PCODEC_LIB_NAME} MODULE)

if (H5PL_BUILD_TESTING)
  file (MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/plugins")
  add_custom_command (
      TARGET     ${H5PCODEC_LIB_TARGET}
      POST_BUILD
      COMMAND    ${CMAKE_COMMAND}
      ARGS       -E copy_if_different
        "$<TARGET_FILE:${H5PCODEC_LIB_TARGET}>"
        "${CMAKE_BINARY_DIR}/plugins/$<TARGET_FILE_NAME:${H5PCODEC_LIB_TARGET}>"
  )
endif ()

if (H5PCODEC_EXPORTED_TARGETS)
  install (
      TARGETS ${H5PCODEC_LIB_TARGET}
      EXPORT ${H5PCODEC_EXPORTED_TARGETS}
      LIBRARY DESTINATION ${H5PCODEC_INSTALL_LIB_DIR} COMPONENT libraries
      ARCHIVE DESTINATION ${H5PCODEC_INSTALL_LIB_DIR} COMPONENT libraries
      RUNTIME DESTINATION ${H5PCODEC_INSTALL_BIN_DIR} COMPONENT libraries
  )
endif ()
