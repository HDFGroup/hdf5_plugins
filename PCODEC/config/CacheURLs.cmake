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
# This is the CacheURLs file.

############################# pcodec ##############################################

set (HDF5_PCODEC_VERSION "1.1.0" CACHE INTERNAL "Version of pcodec to use when building from external source")
set (PCODEC_GIT_URL "https://github.com/pcodec/pcodec.git" CACHE STRING "Use pcodec from GitHub repository" FORCE)
# Commit of tag v1.1.0; change it together with HDF5_PCODEC_VERSION
set (PCODEC_GIT_BRANCH "027bdb4dda4c291c4b4042636458c9932b432971" CACHE STRING "" FORCE)

set (PCODEC_PACKAGE_NAME "pcodec" CACHE STRING "Name of pcodec package" FORCE)

# Corrosion integrates cargo (Rust) builds into CMake; used to build pcodec
set (CORROSION_GIT_URL "https://github.com/corrosion-rs/corrosion.git" CACHE STRING "Corrosion repository" FORCE)
# Commit of tag v0.6.1
set (CORROSION_GIT_BRANCH "1499b14e4906a2890f5cee1547c8848db261753d" CACHE STRING "" FORCE)
