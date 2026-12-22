#
# Copyright by The HDF Group.
# All rights reserved.
#
include (FetchContent)

# Build the cpcodec static library from the pcodec sources with Corrosion,
# which drives cargo from CMake. Cargo.lock pins the Rust crates.
macro (EXTERNAL_PCODEC_LIBRARY)
  FetchContent_Declare (Corrosion
      GIT_REPOSITORY ${CORROSION_GIT_URL}
      GIT_TAG ${CORROSION_GIT_BRANCH}
  )
  FetchContent_Declare (PCODEC
      GIT_REPOSITORY ${PCODEC_GIT_URL}
      GIT_TAG ${PCODEC_GIT_BRANCH}
      SOURCE_SUBDIR do-not-add   # pcodec has no CMakeLists; Corrosion imports the crate below
  )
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
