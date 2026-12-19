#
# Copyright by The HDF Group.
# All rights reserved.
#
include (FetchContent)

# Build the cpcodec static library from the pcodec sources with Corrosion,
# which drives cargo from CMake. Corrosion needs CMake 3.22 or later.
macro (EXTERNAL_PCODEC_LIBRARY compress_type)
  if (CMAKE_VERSION VERSION_LESS "3.22")
    message (FATAL_ERROR "Building pcodec from source needs CMake 3.22 or later (Corrosion)")
  endif ()
  FetchContent_Declare (Corrosion
      GIT_REPOSITORY ${CORROSION_GIT_URL}
      GIT_TAG ${CORROSION_GIT_BRANCH}
  )
  if (${compress_type} MATCHES "GIT")
    FetchContent_Declare (PCODEC
        GIT_REPOSITORY ${PCODEC_URL}
        GIT_TAG ${PCODEC_BRANCH}
        SOURCE_SUBDIR do-not-add   # pcodec has no CMakeLists; Corrosion imports the crate below
    )
  elseif (${compress_type} MATCHES "TGZ")
    FetchContent_Declare (PCODEC
        URL ${PCODEC_URL}
        URL_HASH ""
        SOURCE_SUBDIR do-not-add
    )
  endif ()
  FetchContent_MakeAvailable (Corrosion PCODEC)

  corrosion_import_crate (
      MANIFEST_PATH ${pcodec_SOURCE_DIR}/Cargo.toml
      CRATES cpcodec
      CRATE_TYPES staticlib
      PROFILE release
      LOCKED
  )

  set (PCODEC_FOUND 1)
  set (PCODEC_INCLUDE_DIRS ${pcodec_SOURCE_DIR}/pco_c/include)
  set (PCODEC_LIBRARIES cpcodec)
endmacro ()
