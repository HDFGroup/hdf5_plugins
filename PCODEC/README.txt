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
User-set (all optional):
  [0] compression level 0-12, default 8
  [1] maximum elements per pcodec page, 0 = pcodec default (262144)
  [2] axis to compress along, default 0:
        0     compress the chunk as stored, as one flat sequence in C order
        k > 0 reorder each chunk so that dimension k-1 is contiguous, then
              compress; the order is restored on read
Set by the filter's set_local callback:
  [3] filter format revision (1)
  [4] pcodec dtype code (PCO_TYPE_* in cpcodec.h)
  [5] dataset byte order, 0 = little endian, 1 = big endian
  [6] chunk rank
  [7...] chunk dimensions, slowest-varying first
The element size is not stored, because the pcodec dtype code implies it.

Choosing the axis
-----------------
Pcodec works best on long runs of neighbouring samples from one signal. For
(time, channel) data, such as an NWB ElectricalSeries, a chunk stored in C
order interleaves the channels, so set cd_values[2] = 1 to compress each
channel's samples along time. Chunks can keep any shape. In h5py:

  f.create_dataset("data", data=x, chunks=(6000, 64),
                   compression=<pcodec filter id>, compression_opts=(8, 0, 1))

With the axis set, a raw chunk read with H5Dread_chunk is a pcodec
standalone file of the reordered chunk (dimension k-1 moved last).

Building
--------
From the top-level hdf5_plugins project with -DENABLE_PCODEC=ON, or from
this folder on its own (cmake -DHDF5_ROOT=<hdf5 prefix> .../PCODEC), with either
  -DCPCODEC_ROOT=<prefix with include/cpcodec.h and lib/libcpcodec.a>, or
  -DH5PL_ALLOW_EXTERNAL_SUPPORT=GIT (or TGZ), which fetches pcodec and builds
  cpcodec with cargo through Corrosion (needs a Rust toolchain, CMake 3.22+).

To build cpcodec yourself:
  git clone --branch v1.1.0 https://github.com/pcodec/pcodec.git
  cd pcodec && cargo build --release -p cpcodec
  # library: target/release/libcpcodec.a, header: pco_c/include/

Set H5PL_BUILD_EXAMPLES=ON and H5PL_BUILD_TESTING=ON to build the example
(example/h5ex_d_pcodec.c) and run its tests with ctest: a round trip of a
little-endian int32 dataset, a big-endian float64 dataset and a
(time, channel) int16 dataset compressed along time, an h5dump comparison,
and a check that a corrupted chunk is reported as an error.

Autotools is not supported. The top-level autotools build covers only a few
filters, and building cpcodec needs cargo, which CMake drives via Corrosion.
