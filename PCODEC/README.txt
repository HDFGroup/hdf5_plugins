Pcodec HDF5 filter plugin (PROTOTYPE)
=====================================

Pcodec (https://github.com/pcodec/pcodec, Apache-2.0) is a lossless codec for
numerical sequences. This plugin compresses each chunk into a pcodec
"standalone" file through pcodec's C bindings (the cpcodec crate in pco_c/).

Filter identifier: not yet registered. The prototype uses 400, from the
256-511 range reserved for testing.

Supported types: 8/16/32/64-bit signed and unsigned integers, and IEEE 754
16/32/64-bit floats, in little or big endian byte order.

cd_values
---------
User-set (both optional):
  [0] compression level 0-12, default 8
  [1] maximum elements per pcodec page, 0 = pcodec default (262144)
Set by the filter's set_local callback:
  [2] filter format revision (1)
  [3] pcodec dtype code (PCO_TYPE_* in cpcodec.h)
  [4] element size in bytes
  [5] dataset byte order, 0 = little endian, 1 = big endian
  [6] elements per chunk, low 32 bits
  [7] elements per chunk, high 32 bits

Pcodec sees each chunk as one flat sequence in C order, so it compresses
best when consecutive elements of a chunk are neighbouring samples of one
signal (for example one channel per chunk for (time, channel) data).

Building
--------
From the top-level hdf5_plugins project, with -DENABLE_PCODEC=ON and either
  -DCPCODEC_ROOT=<prefix with include/cpcodec.h and lib/libcpcodec.a>, or
  -DH5PL_ALLOW_EXTERNAL_SUPPORT=GIT (or TGZ), which fetches pcodec and builds
  cpcodec with cargo through Corrosion (needs a Rust toolchain, CMake 3.22+).

To build cpcodec yourself:
  git clone --branch v1.1.0 https://github.com/pcodec/pcodec.git
  cd pcodec && cargo build --release -p cpcodec
  # library: target/release/libcpcodec.a, header: pco_c/include/
