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
cmake_minimum_required (VERSION 3.24)
project (HDF5PCODEC_EX C)

set (dyn_examples
    h5ex_d_pcodec
)

if (USE_SHARED_LIBS)
  add_definitions (-DH5_BUILT_AS_DYNAMIC_LIB)
else ()
  add_definitions (-DH5_BUILT_AS_STATIC_LIB)
endif ()

#run-time loadable pcodec library examples
foreach (example ${dyn_examples})
  add_executable (${example} ${PROJECT_SOURCE_DIR}/${example}.c)
  TARGET_C_PROPERTIES (${example} ${LIB_TYPE})
  target_link_libraries (${example} PRIVATE ${H5PL_HDF5_LINK_LIBS})
  if (NOT WIN32)
    target_link_libraries (${example} PRIVATE ${CMAKE_DL_LIBS})
  endif ()
endforeach ()

if (H5PL_BUILD_TESTING)
  macro (ADD_H5_TEST testname)
    add_test (
        NAME ${testname}-clearall
        COMMAND    ${CMAKE_COMMAND}
            -E remove
            ${testname}.out
            ${testname}.out.err
            ${testname}.ddl.out
            ${testname}.ddl.out.err
            ${testname}.h5
    )
    if (NOT "${last_test}" STREQUAL "")
      set_tests_properties (${testname}-clearall PROPERTIES DEPENDS ${last_test})
    endif ()
    set (last_test "${testname}-clearall")
    if (WIN32)
      set (TESTLIBDIR "${HDF5_TOOLS_DIR}")
    else ()
      set (TESTLIBDIR "${HDF5_LIBRARY_PATH}")
    endif ()
    if (DISABLE_H5PCODEC_ENCODER)
      add_test (
          NAME ${testname}-ERR
          COMMAND "${CMAKE_COMMAND}"
              -D "TEST_PROGRAM=$<TARGET_FILE:${testname}>"
              -D "TEST_ARGS:STRING=${ARGN}"
              -D "TEST_FOLDER=${PROJECT_BINARY_DIR}"
              -D "TEST_EXPECT=1"
              -D "TEST_MASK_ERROR=true"
              -D "TEST_OUTPUT=${testname}.out"
              -D "TEST_REFERENCE=${testname}.tst"
              -D "TEST_SKIP_COMPARE=1"
              -D "TEST_ERRREF=1"
              -D "GREP_ERRREF=Filter present but encoding disabled"
              -D "TEST_LIBRARY_DIRECTORY=${TESTLIBDIR}"
              -D "TEST_ENV_VAR=HDF5_PLUGIN_PATH"
              -D "TEST_ENV_VALUE=${CMAKE_BINARY_DIR}/plugins"
              -P "${H5PCODEC_RESOURCES_DIR}/runTest.cmake"
      )
      set_tests_properties (${testname}-ERR PROPERTIES DEPENDS ${testname}-clearall)
      add_test (
          NAME ${testname}
          COMMAND "${CMAKE_COMMAND}"
              -E copy_if_different
              "${PROJECT_SOURCE_DIR}/testfiles/${testname}.h5" "${PROJECT_BINARY_DIR}/${testname}.h5"
      )
      set_tests_properties (${testname} PROPERTIES DEPENDS ${testname}-ERR)
    else ()
      add_test (
          NAME ${testname}
          COMMAND "${CMAKE_COMMAND}"
              -D "TEST_PROGRAM=$<TARGET_FILE:${testname}>"
              -D "TEST_ARGS:STRING=${ARGN}"
              -D "TEST_FOLDER=${PROJECT_BINARY_DIR}"
              -D "TEST_EXPECT=0"
              -D "TEST_OUTPUT=${testname}.out"
              -D "TEST_REFERENCE=${testname}.tst"
              -D "TEST_LIBRARY_DIRECTORY=${TESTLIBDIR}"
              -D "TEST_ENV_VAR=HDF5_PLUGIN_PATH"
              -D "TEST_ENV_VALUE=${CMAKE_BINARY_DIR}/plugins"
              -P "${H5PCODEC_RESOURCES_DIR}/runTest.cmake"
      )
      set_tests_properties (${testname} PROPERTIES DEPENDS ${testname}-clearall)
    endif ()
    set (last_test "${testname}")
    if (HDF5_BUILD_TOOLS OR HDF5_PROVIDES_TOOLS)
      add_test (
          NAME H5DUMP-${testname}
          COMMAND "${CMAKE_COMMAND}"
              -D "TEST_PROGRAM=${H5PL_HDF5_DUMP_EXECUTABLE}"
              -D "TEST_ARGS:STRING=--enable-error-stack;-p;${testname}.h5"
              -D "TEST_FOLDER=${PROJECT_BINARY_DIR}"
              -D "TEST_OUTPUT=${testname}.ddl.out"
              -D "TEST_EXPECT=0"
              -D "TEST_REFERENCE=${testname}.ddl"
              -D "TEST_MASK_MOD=YES"
              -D "TEST_LIBRARY_DIRECTORY=${TESTLIBDIR}"
              -D "TEST_ENV_VAR=HDF5_PLUGIN_PATH"
              -D "TEST_ENV_VALUE=${CMAKE_BINARY_DIR}/plugins"
              -P "${H5PCODEC_RESOURCES_DIR}/runTest.cmake"
      )
      set_tests_properties (H5DUMP-${testname} PROPERTIES
          WORKING_DIRECTORY "${PROJECT_BINARY_DIR}"
          DEPENDS ${testname})
      set (last_test "H5DUMP-${testname}")
    endif ()
  endmacro ()

  # Test that reading a .h5 with corrupt pcodec data properly throws an error
  # via the pcodec filter
  macro (ADD_H5_DUMPFAIL_TEST testname errmsg)
    if (HDF5_BUILD_TOOLS OR HDF5_PROVIDES_TOOLS)
      add_test (
          NAME H5DUMP-${testname}
          COMMAND "${CMAKE_COMMAND}"
              -D "TEST_PROGRAM=${H5PL_HDF5_DUMP_EXECUTABLE}"
              -D "TEST_ARGS:STRING=--enable-error-stack;-d;/DS1;${testname}.h5"
              -D "TEST_FOLDER=${PROJECT_BINARY_DIR}"
              -D "TEST_EXPECT=1"
              -D "ERROR_APPEND=1"
              -D "TEST_GREP_COMPARE=1"
              -D "TEST_OUTPUT=${testname}.out"
              -D "TEST_REFERENCE=${errmsg}"
              -D "TEST_LIBRARY_DIRECTORY=${TESTLIBDIR}"
              -D "TEST_ENV_VAR=HDF5_PLUGIN_PATH"
              -D "TEST_ENV_VALUE=${CMAKE_BINARY_DIR}/plugins"
              -P "${H5PCODEC_RESOURCES_DIR}/runTest.cmake"
      )
      set_tests_properties (H5DUMP-${testname} PROPERTIES
          WORKING_DIRECTORY "${PROJECT_BINARY_DIR}"
          DEPENDS ${last_test})
      set (last_test "H5DUMP-${testname}")
    endif ()
  endmacro ()

  # --------------------------------------------------------------------
  # Copy all the HDF5 files from the source directory into the test directory
  # --------------------------------------------------------------------
  set (LIST_HDF5_TEST_FILES
      h5ex_d_pcodec_corrupt.h5
  )
  set (LIST_OTHER_TEST_FILES
      h5ex_d_pcodec.ddl
      h5ex_d_pcodec.tst
  )

  foreach (h5_file ${LIST_HDF5_TEST_FILES} ${LIST_OTHER_TEST_FILES})
    HDFTEST_COPY_FILE("${PROJECT_SOURCE_DIR}/testfiles/${h5_file}" "${PROJECT_BINARY_DIR}/${h5_file}" "pcodec_files")
  endforeach ()
  add_custom_target(pcodec_files ALL COMMENT "Copying files needed by pcodec tests" DEPENDS ${pcodec_files_list})

  ADD_H5_TEST (h5ex_d_pcodec)

  ADD_H5_DUMPFAIL_TEST (h5ex_d_pcodec_corrupt "pcodec decompression failed")

  # --------------------------------------------------------------------
  # Dump the committed file, so that a pcodec upgrade or a change in the
  # chunk layout can't break existing files unnoticed. It has the same name
  # as the file the example writes, so it goes in its own folder.
  # --------------------------------------------------------------------
  if (HDF5_BUILD_TOOLS OR HDF5_PROVIDES_TOOLS)
    foreach (ref_file h5ex_d_pcodec.h5 h5ex_d_pcodec.ddl)
      HDFTEST_COPY_FILE("${PROJECT_SOURCE_DIR}/testfiles/${ref_file}" "${PROJECT_BINARY_DIR}/reference/${ref_file}" "pcodec_reference_files")
    endforeach ()
    add_custom_target(pcodec_reference_files ALL COMMENT "Copying reference files needed by pcodec tests" DEPENDS ${pcodec_reference_files_list})
    add_test (
        NAME H5DUMP-h5ex_d_pcodec_reference
        COMMAND "${CMAKE_COMMAND}"
            -D "TEST_PROGRAM=${H5PL_HDF5_DUMP_EXECUTABLE}"
            -D "TEST_ARGS:STRING=--enable-error-stack;-p;h5ex_d_pcodec.h5"
            -D "TEST_FOLDER=${PROJECT_BINARY_DIR}/reference"
            -D "TEST_OUTPUT=h5ex_d_pcodec.ddl.out"
            -D "TEST_EXPECT=0"
            -D "TEST_REFERENCE=h5ex_d_pcodec.ddl"
            -D "TEST_MASK_MOD=YES"
            -D "TEST_LIBRARY_DIRECTORY=${TESTLIBDIR}"
            -D "TEST_ENV_VAR=HDF5_PLUGIN_PATH"
            -D "TEST_ENV_VALUE=${CMAKE_BINARY_DIR}/plugins"
            -P "${H5PCODEC_RESOURCES_DIR}/runTest.cmake"
    )
  endif ()

  # --------------------------------------------------------------------
  # Datatypes, axes, page sizes and invalid input
  # --------------------------------------------------------------------
  if (NOT DISABLE_H5PCODEC_ENCODER)
    add_executable (test_pcodec_filter ${PROJECT_SOURCE_DIR}/test_pcodec_filter.c)
    TARGET_C_PROPERTIES (test_pcodec_filter ${LIB_TYPE})
    target_link_libraries (test_pcodec_filter PRIVATE ${H5PL_HDF5_LINK_LIBS})
    add_test (
        NAME test_pcodec_filter
        COMMAND "${CMAKE_COMMAND}"
            -D "TEST_PROGRAM=$<TARGET_FILE:test_pcodec_filter>"
            -D "TEST_ARGS:STRING="
            -D "TEST_FOLDER=${PROJECT_BINARY_DIR}"
            -D "TEST_EXPECT=0"
            -D "TEST_SKIP_COMPARE=1"
            -D "TEST_OUTPUT=test_pcodec_filter.out"
            -D "TEST_LIBRARY_DIRECTORY=${TESTLIBDIR}"
            -D "TEST_ENV_VAR=HDF5_PLUGIN_PATH"
            -D "TEST_ENV_VALUE=${CMAKE_BINARY_DIR}/plugins"
            -P "${H5PCODEC_RESOURCES_DIR}/runTest.cmake"
    )
  endif ()

endif ()
