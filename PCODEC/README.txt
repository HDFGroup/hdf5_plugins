Pcodec HDF5 filter plugin
=========================

Pcodec (https://github.com/pcodec/pcodec, Apache-2.0) is a lossless codec for
numerical sequences. This plugin compresses each chunk into a pcodec
"standalone" file through pcodec's C bindings (the cpcodec crate in pco_c/).

Filter identifier: 32036, registered with The HDF Group.

Supported types: 8/16/32/64-bit signed and unsigned integers, and IEEE 754
16/32/64-bit floats, in little or big endian byte order. Integers with padding
bits (a precision smaller than the element size) and floats that are not
standard IEEE 754 are rejected when the dataset is created.

cd_values
---------
User-set (all optional):
  [0] compression level 0-12, default 8. Higher values are lowered to 12.
  [1] maximum elements per pcodec page, 0 = pcodec default (262144), at most
      16777216 (2^24)
  [2] axis to compress along, default 0:
        0     compress the chunk as stored, as one flat sequence in C order
        k > 0 reorder each chunk so that dimension k-1 is contiguous, then
              compress; the order is restored on read
Set by the filter's set_local callback:
  [3] filter format revision (1)
  [4] pcodec dtype code (PCO_TYPE_* in cpcodec.h):
        1 = uint32, 2 = uint64, 3 = int32, 4 = int64, 5 = float32,
        6 = float64, 7 = uint16, 8 = int16, 9 = float16, 10 = uint8, 11 = int8
  [5] dataset byte order, 0 = little endian, 1 = big endian
  [6] chunk rank
  [7...] chunk dimensions, slowest-varying first
The element size is not stored, because the pcodec dtype code implies it.

Each chunk dimension must be smaller than 2^32. A filter that changes the
size of the data, such as fletcher32, must come after pcodec, not before it.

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

Reordering along an earlier axis helps most on independent 2-D
(time, channel) matrices, where each channel varies smoothly in time while
adjacent channels are unrelated (for example, ~20% smaller chunks on
multi-channel telemetry and up to ~27% on multi-horizon forecasts at
level 8). On spatially correlated 3-D (time, lat, lon) grids such as
weather forecasts, moving time last (axis = 1) is strongly variable-
dependent: it can shrink variables with smoother temporal than spatial
variation (e.g. -25% on 2 m temperature in (32, 190, 228) grids) while
making spatially smoother fields significantly larger (e.g. +69% to +156%
on pressure, cloud cover, and radiation). Benchmark each variable before
enabling axis > 0 on multi-dimensional spatial grids.

Building
--------
The filter is built from the top-level hdf5_plugins project with
-DENABLE_PCODEC=ON, or from this folder on its own
(cmake -DHDF5_ROOT=<hdf5 prefix> .../PCODEC). Both need CMake 3.24 or later.
There are two ways to provide cpcodec, pcodec's C library:

1. Prebuilt (recommended): -DCPCODEC_ROOT=<prefix>. The prefix must contain
   include/cpcodec.h, include/cpcodec_generated.h and the library in lib/.
   This route is used whenever CPCODEC_ROOT is set. To create a prefix:

     git clone --branch v1.1.0 https://github.com/pcodec/pcodec.git
     cd pcodec
     cargo build --release --locked -p cpcodec
     mkdir -p <prefix>/include <prefix>/lib
     cp pco_c/include/*.h <prefix>/include/
     cp target/release/libcpcodec.a <prefix>/lib/

   With MSVC, the library is target/release/cpcodec.lib.

   A static cpcodec needs some system libraries. If linking fails with
   undefined symbols, set CPCODEC_SYSTEM_LIBS to the list this prints:

     cargo rustc --release --locked -p cpcodec --crate-type staticlib -- \
       --print native-static-libs

2. From source: -DH5PL_ALLOW_EXTERNAL_SUPPORT=GIT. CMake fetches pcodec and
   Corrosion at pinned commits and builds cpcodec with cargo. This needs a Rust
   toolchain and network access.

H5PL_ALLOW_EXTERNAL_SUPPORT=TGZ is not supported without CPCODEC_ROOT, because
cargo would still download the Rust crates.

Platforms
---------
The filter is tested on 64-bit Linux, macOS (one architecture at a time) and
Windows with MSVC. These are untested and not supported for now:
  - MinGW
  - 32-bit builds
  - macOS universal binaries
  - MSVC builds with the static runtime (/MT)

Testing
-------
Set H5PL_BUILD_EXAMPLES=ON and H5PL_BUILD_TESTING=ON to build the example
(example/h5ex_d_pcodec.c) and run its tests with ctest: a round trip of a
little-endian int32 dataset, a big-endian float64 dataset and a
(time, channel) int16 dataset compressed along time, an h5dump comparison,
a check that the committed file can still be read, and a check that a corrupted
chunk is reported as an error. test_pcodec_filter covers every datatype, byte
order and axis, small pages, and invalid input.

Licenses
--------
Additional_Legal/LICENSE is the license of pcodec. THIRD_PARTY_LICENSES.txt in
the same folder covers the Rust crates that are linked into the plugin. Its
first lines say how to regenerate it.

Autotools is not supported. The top-level autotools build covers only a few
filters, and building cpcodec needs cargo, which CMake drives via Corrosion.
