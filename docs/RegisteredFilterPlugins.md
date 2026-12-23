# Registered HDF5 Filter Plugins

This document holds the official information about registered HDF5 filter plugins. It is part of the [HDF5 Filter Plugins](https://github.com/HDFGroup/hdf5_plugins) repository which conveniently hosts the code, as well as build and packaging instructions for a selection of popular HDF5 filter plugins.

Information about HDF5 filters and creating their plugins can be found in the HDF5 [documentation](https://support.hdfgroup.org/documentation/hdf5/latest/_h5_p_l__u_g.html#sec_filter_plugins). How filters fit in the library data I/O operations is described in the [Data Pipeline](https://support.hdfgroup.org/documentation/hdf5/latest/_h5_d__u_g.html#subsubsec_dataset_transfer_pipe) documentation.

## How to Register HDF5 Filter Plugin

Any member of the HDF5 community can register a plugin for their or a third-party filter. To register a filter plugin, please contact The HDF Group's [Helpdesk](mailto:help@hdfgroup.org) with as much of the following information as possible:

* Maintainer's contact information. Minimum an email address, preferably additional information like personal website, GitHub or social network handles. More ways to contact the responsible maintainer is better.
* Filter plugin's respository.
* Description of the new plugin including the specifics of the filter parameters (`cd_nelmts` and `cd_values[]`) supported by the plugin.
* A proposed **canonical name** for the filter. This is the short, stable string identifier that an `H5Z_class3_t` plugin will advertise in its `name` field and that the library will write into the on-disk filter-pipeline message. The canonical name must be non-empty, no more than 255 bytes, drawn from the character class `[A-Za-z0-9_.-]`, and is matched case-sensitively. See [Canonical Names](#canonical-names-h5z_class3_t-plugin-class) below for details. (Existing `H5Z_class1_t`/`H5Z_class2_t` plugins without a canonical name continue to work unchanged; this only becomes load-bearing when a plugin opts into the v3 plugin class.)
* Links to any relevant documentation, including the licensing information.

Upon receiving a request with the above information, HDF Group will register the new plugin by assigning it a filter plugin _identifier_. The current policy for assigning an identifier is explained below:

| Plugin Identifier Values | Description |
|--------------------------|-------------|
| `0`–`255` | These values are reserved for plugins predefined and registered by the HDF5 library and of use to the general public. |
| `256`–`511` | The values in this range are intended for testing only and can be temporarily used by any organization. No attempts are made to resolve numbering conflicts, as all definitions are temporary. |
| `512`–`32,767` | The values within this range are managed by The HDF Group and intended for filter plugins nominally requested, developed, or maintained by third parties. |
| `32,768`–`65,535` | The values in this range are designated for internal company use or application testing when assessing a feature. The HDF Group does not track or document the use of filter plugins within this range. |

## List of Filter Plugins Registered with The HDF Group

The **Canonical Name** column is the string identifier used by `H5Z_class3_t` plugins. Entries marked _(proposed)_ are pending confirmation by the plugin maintainer; see [Canonical Names](#canonical-names-h5z_class3_t-plugin-class) and the [tracking issue](https://github.com/HDFGroup/hdf5_plugins/issues/255).

| Plugin Identifier | Canonical Name | For Filter | Short Description|
|--------|--------|----------------|---------------------|
|`257`     |`hzip-silo` |<a href="#hzip">hzip</a> |hzip compression used in Silo|
|`258`     |`fpzip-silo` |<a href="#fpzip">fpzip</a> |Duplicate of plugin `32014`|
|`305`     |`lzo` _(proposed)_ |<a href="#lzo">LZO</a> |LZO lossless compression used by PyTables|
|`307`     |`bzip2` _(proposed)_ |<a href="#bzip2">BZIP2</a>   |BZIP2 lossless compression used by PyTables|
|`32000`   |`lzf` _(proposed)_ |<a href="#lzf">LZF</a> |LZF lossless compression used by the h5py package|
|`32001`   |`blosc` _(proposed)_ |<a href="#blosc">BLOSC</a>   |Blosc lossless compression used by PyTables|
|`32002`   |`mafisc` _(proposed)_ |<a href="#mafisc">MAFISC</a>  |Modified LZMA compression filter, MAFISC (Multidimensional Adaptive Filtering Improved Scientific data Compression)|
|`32003`   |`snappy` _(proposed)_ |<a href="#snappy">Snappy</a>  |Snappy lossless compression|
|`32004`   |`lz4` _(proposed)_ |<a href="#lz4">LZ4</a> |LZ4 fast lossless compression algorithm|
|`32005`   |`apax` _(proposed)_ |<a href="#apax">APAX</a>    |Samplify’s APAX Numerical Encoding Technology|
|`32006`   |`cbf` _(proposed)_ |<a href="#cbf">CBF</a> |All imgCIF/CBF compressions and decompressions, including Canonical, Packed, Packed Version 2, Byte Offset and Nibble Offset|
|`32007`   |`jpeg-xr` _(proposed)_ |<a href="#jpeg-xr">JPEG-XR</a> |Enables images to be compressed/decompressed with JPEG-XR compression|
|`32008`   |`bitshuffle` _(proposed)_ |<a href="#bitshuffle">bitshuffle</a>  |Extreme version of shuffle filter that shuffles data at bit level instead of byte level|
|`32009`   |`spdp` |<a href="#spdp">SPDP</a>    |SPDP fast lossless compression algorithm for single- and double-precision floating-point data|
|`32010`   |`lpc-rice` _(proposed)_ |<a href="#lpc-rice">LPC-Rice</a>    |LPC-Rice multi-threaded lossless compression|
|`32011`   |`ccsds-123` _(proposed)_ |<a href="#ccsds-123">CCSDS-123</a>   |ESA CCSDS-123 multi-threaded compression filter|
|`32012`   |`jpeg-ls` _(proposed)_ |<a href="#jpeg-ls">JPEG-LS</a> |CharLS JPEG-LS multi-threaded compression filter|
|`32013`   |`zfp` |<a href="#zfp">zfp</a> |Lossy & lossless compression of floating point and integer datasets to meet rate, accuracy, and/or precision targets.|
|`32014`   |`fpzip` |<a href="#fpzip">fpzip</a>   |Fast and Efficient Lossy or Lossless Compressor for Floating-Point Data|
|`32015`   |`zstd` |<a href="#zstandard">Zstandard</a>   |Real-time compression algorithm with wide range of compression / speed trade-off and fast decoder|
|`32016`   |`b3d` _(proposed)_ |<a href="#b3d">B³D</a> |GPU based image compression method developed for light-microscopy applications|
|`32017`   |`sz` |<a href="#sz">SZ</a>  |An error-bounded lossy compressor for scientific floating-point data|
|`32018`   |`fcidecomp` _(proposed)_ |<a href="#fcidecomp">FCIDECOMP</a>   |EUMETSAT CharLS compression filter for use with netCDF|
|`32019`   |`jpeg` |<a href="#jpeg">JPEG</a>    |Jpeg compression filter|
|`32020`   |`vbz` _(proposed)_ |<a href="#vbz">VBZ</a> |Compression filter for raw dna signal data used by Oxford Nanopore|
|`32021`   |`fapec` |<a href="#fapec">FAPEC</a>  | Versatile and efficient data compressor supporting many kinds of data and using an outlier-resilient entropy coder|
|`32022`   |`bitgroom` _(proposed)_ |<a href="#bitgroom">BitGroom</a>    |The BitGroom quantization algorithm|
|`32023`   |`granular-bitround` _(proposed)_ |<a href="#gbr">Granular BitRound (GBR)</a> |The GBR quantization algorithm is a significant improvement to the BitGroom filter|
|`32024`   |`sz3` |<a href="#sz3">SZ3</a> |A modular error-bounded lossy compression framework for scientific datasets|
|`32025`   |`delta-rice` _(proposed)_ |<a href="#delta-rice">Delta-Rice</a>  |Lossless compression algorithm optimized for digitized analog signals based on delta encoding and rice coding|
|`32026`   |`blosc2` _(proposed)_ |<a href="#blosc2">BLOSC2</a>   |The recent new-generation version of the Blosc compression library|
|`32027`   |`flac` _(proposed)_ |<a href="#flac">FLAC</a>    |FLAC audio compression filter in HDF5|
|`32028`   |`sperr` |<a href="#sperr">SPERR</a>    |SPERR is a lossy scientific (floating-point) data compressor that produces one of the best rate-distortion curves|
|`32029`   |`terse-prolix` _(proposed)_ |<a href="#trpx">TERSE/PROLIX</a>    |A lossless and fast compression of the diffraction data|
|`32030`   |`ffmpeg` _(proposed)_ |<a href="#ffmpeg">FFMPEG</a>    |A lossy compression filter based on ffmpeg video library|
|`32031`   |`jpeg2000` |<a href="#jpeg2000">JPEG2000</a>    | A compression filter for lossy and lossless coding|
|`32032`   |`bitround` _(proposed)_ |<a href="#bitround">BitRound</a>    | The BitRound floating-point value quantization algorithm |
|`32033`   |`htj2k` _(proposed)_ |<a href="#htj2k">HTJ2K</a>    | High-Throughput JPEG 2000 (HTJ2K) compression |
|`32034`   |`phidelity_sci` _(proposed)_ |<a href="#phidelity-sci">Phidelity Sci</a>    | Error-bounded lossy and lossless compression of floating-point data |
|`32035`   |`h5z-mans` _(proposed)_ |<a href="#mans">MANS</a>    | Lossless compression of unsigned 16-bit and 32-bit integer data |

> [!NOTE]
> Please contact the maintainer of a filter plugin for help with the plugin or its filter in the HDF5 library.

## Canonical Names (`H5Z_class3_t` plugin class)

Starting with the v3 filter plugin class (`H5Z_class3_t`), introduced in HDF5 2.x, every registered filter has a **canonical name**: a short, stable string identifier used by callers, tools, and the on-disk format.

### Where the canonical name appears

* **In the plugin source.** An `H5Z_class3_t` plugin sets its `name` to the canonical name.
* **In the file.** When an HDF5 library that supports `H5Z_class3_t` adds a filter to a dataset's pipeline, it writes the canonical name into the filter-pipeline message (`H5O_PLINE`), so tools like `h5dump` can identify the filter even when the plugin shared library is not installed.
* **In the API.** The forthcoming `H5Pappend_filter("canonical_name", "params")` interface accepts the canonical name to identify the filter, and accepts a TOML inline table parameter string for typed configuration. (Numeric filter IDs continue to work via the existing `H5Pset_filter` interface.)
* **In CLI tools.** `h5repack`, `h5dump`, and other tools display the canonical name when printing filter information.

### Syntactic rules

* Non-NULL, non-empty.
* At most 255 bytes.
* Drawn from the character class `[A-Za-z0-9_.-]`.
* Matched case-sensitively.

Registrations that violate these rules are rejected by `H5Zregister()` with `H5E_BADVALUE`.

### Allocation

The HDF Group assigns a canonical name alongside the numeric `id` at filter-registration time. First-registered wins, exactly as for numeric IDs: if two plugins claim the same canonical name in one process, the second `H5Zregister()` call is rejected with `H5E_CANTREGISTER`. Coordination through this registry is the only guarantee that, for example, `"zfp"` means the same plugin on every system.

### Self-namespacing (non-normative)

Third-party plugins that have not gone through HDF Group filter registration should self-namespace their canonical names (for example, `org.example.fastlz`) to make accidental collisions vanishingly unlikely. Coordinated registration through The HDF Group remains the recommended path for plugins that want a short, bare name.

### Updating an existing registration for `H5Z_class3_t`

Existing filter plugins continue to work unchanged with HDF5 2.x; the canonical name only becomes load-bearing when a plugin opts into the new `H5Z_class3_t` class. Maintainers of currently registered plugins should:

1. Review the proposed canonical name in the table above for your filter ID.
2. Confirm or propose a correction by replying on the [tracking issue](https://github.com/HDFGroup/hdf5_plugins/issues/255) or contacting the HDF Group [Helpdesk](mailto:help@hdfgroup.org). Confirmations replace _(proposed)_ in the table.
3. When porting the plugin to `H5Z_class3_t`, set the `name` field to the registered canonical name byte-identically.

See the HDF5 RFC on string-configured filters (RFC-HDFG-2026-001) for the full v3 design.

## Information about Registered Filter Plugins

### hzip <a name="hzip"></a>

#### Filter Description

Hzip is a compression algorithm for lossless compression of structured and unstructured meshes composed of cells with hypercube topology. Hzip was written by Peter Lindstrom at LLNL, and is based on the algorithm described in the paper: Peter Lindstrom and Martin Isenburg, "Lossless Compression of Hexahedral Meshes," IEEE Data Compression Conference, March 2008, 192-201. https://doi.org/10.1109/DCC.2008.12. More information at https://computing.llnl.gov/projects/hzip.

#### Plugin ID `257` Information

See above.

##### Contact

Mark Miller<br/>
Email: miller86 at llnl dot gov

---

### LZO <a name="lzo"></a>

#### Filter Description
LZO is a portable lossless data compression library written in ANSI C. Reliable and thoroughly tested. High adoption - each second, terabytes of data are compressed by LZO. There have been no bugs since the first release back in 1996. Offers pretty fast compression and *extremely* fast decompression. Includes slower compression levels achieving a quite competitive compression ratio while still decompressing at this very high speed. Distributed under the terms of the GNU General Public License (GPL v2+). Commercial licenses are available on request. Military-grade stability and robustness.

http://www.oberhumer.com/opensource/lzo/

#### Plugin ID `305` Information

Number of `cd_values[]` parameters is up to 3 (`cd_nelmts` can be `1`, `2`, or `3`).

| `cd_values[]` | Description |
|---|---|
| `[0]` | Complevel, currently no effect. |
| `[1]` | Table `VERSION` attribute. |
| `[2]` | An enum identifying one of: `Table`, `Array`, `EArray`, `VLArray`, `CArray`. |

`h5repack` filter parameters for the `--filter` option: `<objects list>:UD=305,0,3,<cd_values[0]>,<cd_values[1]>,<cd_values[2]>`.

Documentation: http://www.pytables.org.

##### Contact
Francesc Alted<br/>
Email: faltet at pytables dot org

---

### BZIP2 <a name="bzip2"></a>

#### Filter Description
bzip2 is a freely available, patent-free, high-quality data compressor. It typically compresses files to within 10% to 15% of the best available techniques (the PPM family of statistical compressors), whilst being around twice as fast at compression and six times faster at decompression. More information: http://www.bzip.org.

#### Plugin ID `307` Information

Number of `cd_values[]` parameters is 1 (`cd_nelmts = 1`).

| `cd_values[]` | Description |
|---|---|
| `[0]` | Compression block size in units of 100 kilobytes with range `1`-`9`. |

`h5repack` filter parameters for the `--filter` option: `<objects list>:UD=307,0,1,<cd_values[0]>`.

Documentation: http://www.pytables.org.

##### Contact
Francesc Alted<br/>
Email: faltet at pytables dot org

---

### LZF <a name="lzf"></a>

#### Filter Description
The LZF filter is an alternative DEFLATE-style compressor for HDF5 datasets, using the free LZF library by Marc Alexander Lehmann. Its main benefit over the built-in HDF5 DEFLATE filter is speed; in memory-to-memory operation as part of the filter pipeline, it typically compresses 3x-5x faster than DEFLATE, and decompresses 2x faster, while maintaining 50% to 90% of the DEFLATE compression ratio.

LZF can be used to compress any data type, and requires no compile-time or run-time configuration. The filter is written in C and can be included directly in C or C++ applications; it has no external dependencies. The license is 3-clause BSD (virtually unrestricted, including commercial applications).

The LZF library homepage: http://home.schmorp.de/marc/liblzf.html

#### Plugin ID `32000` Information

Number of `cd_values[]` parameters is 3 (`cd_nelmts = 3`).

| `cd_values[]` | Description |
|---|---|
| `[0]` | Plugin revision number, starting from 1. |
| `[1]` | LZF compression filter version number. |
| `[2]` | Pre-computed chunk size in bytes. |

`h5repack` example for the `--filter` option: `<objects list>:32000,1,3,<cd_values[0]>,<cd_values[1]>,<cd_values[2]>`.

The LZF filter plugin was developed as part of the [h5py](http://h5py.org) project, which implements a general-purpose interface to HDF5 from Python. More information, downloads, and benchmarks, are available at http://h5py.org/lzf/.

##### Contact

Andrew Collette<br/>
http://h5py.org

---

### Blosc <a name="blosc"></a>

#### Filter Description
Blosc is a high-performance compressor optimized for binary data. It has been designed to compress data very fast, at the expense of achieving lesser compression ratios than, say, zlib+shuffle. It is mainly meant to not introduce a significant delay when dealing with data stored in high-performance I/O systems (like large RAID cabinets or even the OS filesystem memory cache). It uses advanced cache-efficient techniques to reduce activity on the memory bus as much as possible. It also leverages SIMD (SSE2) and multi-threading capabilities present in modern multicore processors to accelerate the compression/decompression process to a maximum.

http://blosc.org/<br/>
http://www.pytables.org

#### Plugin ID `32001` Information

Number of `cd_values[]` parameters is up to 7. First four parameters are reserved.

| `cd_values[]` | Description |
|---|---|
| `[0]` | Plugin revision number. (reserved) |
| `[1]` | Blosc format version. (reserved) |
| `[2]` | Datatype size. (reserved) |
| `[3]` | Pre-computed chunk size in bytes. (reserved) |
| `[4]` | `0` (no compression) through `9` (maximum compression). (optional) |
| `[5]` | `0` (no shuffle), `1` (byte-wise shuffle), `2` (bit-wise shuffle). (optional) |
| `[6]` | `0` (BLOSCLZ), `1` (LZ4), `2` (LZ4HC), `3` (SNAPPY), `4` (ZLIB), `5` (ZSTD). (optional) |

`h5repack` example for the `--filter` option: `<objects list>:UD=32001,0,7,<cd_values[0]>,<cd_values[1]>,<cd_values[2]>,<cd_values[3]>,[<cd_values[4]>,<cd_values[5]>,<cd_values[6]>,<cd_values[7]>]`.

Common `h5repack` `--filter` parameters:

|  Filter |  `--filter` option |
|----|-----|
| default | `<objects list>:UD=32001,0,0` |
| BLOSCLZ | `<objects list>:UD=32001,0,7,0,0,0,0,5,1,0` |
| LZ4 | `<objects list>:UD=32001,0,7,0,0,0,0,5,1,1` |
| LZ4HC | `<objects list>:UD=32001,0,7,0,0,0,0,5,1,2` |
| SNAPPY | `<objects list>:UD=32001,0,7,0,0,0,0,5,1,3` |
| ZLIB |  `<objects list>:UD=32001,0,7,0,0,0,0,5,1,4` |
| ZSTD | `<objects list>:UD=32001,0,7,0,0,0,0,5,1,5` |

##### Contact

Francesc Alted<br/>
Email: faltet at pytables dot org

---

### MAFISC <a name="mafisc"></a>

#### Filter Description
This compressing filter exploits the multidimensionality and smoothness characterizing many scientific data sets. It adaptively applies some filters to preprocess the data and uses lzma as the actual compression step. It significantly outperforms pure lzma compression on most datasets.

The software is currently under a rather unrestrictive two-clause BSD-style license: http://wr.informatik.uni-hamburg.de/research/projects/icomex/mafisc.

#### Plugin ID `32002` Information

Number of `cd_values[]` parameters is variable. The first is required and the rest must be in the specific order.

| `cd_values[]` | Description |
|---|---|
| `[0]` | Version with value `0`. (required) |
| `[1]` | `datasetId` (reserved) |
| `[2]` | `dataTypeSize` in bytes. (reserved) |
| `[3]` | `isFloat`: `1` if the datatype is a floating-point type. (reserved) |
| `[4]` | Byte order. Values same as `H5T_order_t` [struct](https://support.hdfgroup.org/documentation/hdf5/latest/_h5_tpublic_8h.html#a2a6a8eb856a0829fecaac60f803c9fd0). (reserved) |
| `[5]` | Chunk rank (number of chunk's dimensions). (reserved) |
| `[6]` and following | Chunk dimension sizes, as many as the chunk rank. (reserved) |

`h5repack` example for the `--filter` option: `<objects list>:UD=32002,0,7,...`.

##### Contact

Nathanael Huebbe<br/>
Email: nathanael.huebbe at informatik dot uni-hamburg dot de

---

### Snappy <a name="snappy"></a>

#### Filter Description
Snappy-CUDA is a compression/decompression library that leverages GPU processing power to compress/decompress data. The Snappy compression algorithm does not aim for maximum compression or compatibility with any other compression library; instead, it aims for very high speeds and reasonable compression. For instance, compared to the fastest mode of zlib, the reference implementation of Snappy on the CPU is an order of magnitude faster for most inputs, but the resulting compressed files are anywhere from 20% to 100% bigger.

https://github.com/google/snappy

#### Plugin ID `32003` Information

https://github.com/lucasvr/snappy-cuda

##### Contact

Lucas C. Villa Real<br/>
Email: lucasvr at gmail dot com

---

### LZ4 <a name="lz4"></a>

#### Filter Description
LZ4 is a very fast lossless compression algorithm, providing compression speed at 300 MB/s per core, scalable with multi-cores CPU. It also features an extremely fast decoder, with speeds up and beyond 1GB/s per core, typically reaching RAM speed limits on multi-core systems.

The filter's source code is available from https://github.com/lz4/lz4.

#### Plugin ID `32004` Information

Number of `cd_values[]` parameters is up to two (`cd_nelmts <= 2`).

| `cd_values[]` | Description |
|---|---|
| `[0]` | Block size in bytes at most 2,113,929,216 bytes. Default is 1 GiB (1,073,741,824 bytes). (optional) |
| `[1]` | Encoder selector, stored unsigned but interpreted as signed `int`. Negative values store as their two's-complement bit pattern, so `-8` prints as `4294967288` in `h5dump -p`. (optional) |

`cd_values[1]` follows liblz4's `lz4frame` signed compression-level convention:

 * `>= 2` selects `LZ4_compress_HC` at that level (`2..12`; higher values clamp to `12`, and `9` is the LZ4HC default).
 * `0` or `1` selects the default fast encoder (`LZ4_compress_default`, acceleration `1`).
 * A negative value selects `LZ4_compress_fast` with acceleration = `-cd_values[1] + 1` (so `-1` is acceleration `2`), clamped below at `-65536` (acceleration `LZ4_ACCELERATION_MAX`, currently `65537`). To request a specific acceleration `A >= 2`, set `cd_values[1] = 1 - A` (e.g. acceleration `9` → `-8`).
 The description of the chunk binary format produced by this plugin is at [LZ4_HDF5_format.md](https://github.com/HDFGroup/hdf5_plugins/blob/master/LZ4/LZ4_HDF5_format.md).

`h5repack` examples for the `--filter` option:
* default encoder, default block size: `<objects list>:UD=32004,0,0`
* LZ4HC level 9 (archival), default block size: `<objects list>:UD=32004,0,2,0,9`

https://github.com/HDFGroup/hdf5_plugins/tree/master/LZ4/

##### Contact

HDF Group Helpdesk<br/>
Email: help at hdfgroup dot org

---

### APAX <a name="apax"></a>

#### Plugin ID `32005` Information

It appears to be no longer available.

---

### CBF <a name="cbf"></a>

#### Filter Description
All imgCIF/CBF compressions and decompressions, including Canonical, Packed, Packed Version 2, Byte Offset and Nibble Offset. License Information: GPL and LGPL.

#### Plugin ID `32006` Information

None.

##### Contact

Herbert J. Bernstein<br/>
Email: yayahjb at gmail dot com

---

### JPEG-XR <a name="jpeg-xr"></a>

#### Filter Description
Filter that allows HDF5 image datasets to be compressed or decompressed using the JPEG-XR compression method.

#### Plugin ID `32007` Information

None.

##### Contact

Marvin Albert<br/>
Email: marvin dot albert at gmail dot com

---

### Bitshuffle <a name="bitshuffle"></a>

#### Filter Description
Bitshuffle is an algorithm that rearranges typed, binary data for improving compression, and is algorithmically similar to HDF5's Shuffle filter except it operates at the bit level instead of the byte level. This does not in itself compress the data, only rearranges it for more efficient compression. The actual compression is performed by one of the LZF, LZ4, or ZSTD libraries.

Arranging a typed data array in to a matrix with the elements as the rows and the bits within the elements as the columns, Bitshuffle "transposes" the matrix, such that all the least-significant-bits are in a row, etc. This transpose is performed within blocks of data roughly 8 kB long to fit comfortably within CPU's L1 cache as well as be well matched window of the LZF compression library.

https://github.com/kiyo-masui/bitshuffle

#### Plugin ID `32008` Information

Number of `cd_values[]` parameters is up to 11 but first 3 are reserved (`cd_nelmts` values: `3`, `4`,...`10`).

| `cd_values[]` | Description |
|---|---|
| `[0]` | Bitshuffle major version (reserved) |
| `[1]` | Bitshuffle minor version (reserved) |
| `[2]` | Datatype size in bytes (reserved) |
| `[3]` | Block size in dataset elements. It needs to be divisible by eight. If `0` the default is a value that fits in 8 KiB. |
| `[4]` | `0` (no compression), `2` (`BSHUF_H5_COMPRESS_LZ4`), `3` (`BSHUF_H5_COMPRESS_ZSTD`) |
| `[5]` | Compression level if `BSHUF_H5_COMPRESS_ZSTD`. See <a href="#zstandard">Zstandard</a>. |

`h5repack` example for the `--filter` option: `<objects list>:UD=32025,0,2,<cd_values[0]>,<cd_values[1]>`.

Repository: https://github.com/HDFGroup/hdf5_plugins/tree/master/BSHUF/src

##### Contact

Kiyoshi Masui<br/>
Email: kiyo at physics dot ubc dot ca

---

### SPDP <a name="spdp"></a>

#### Filter Description
SPDP is a fast, lossless, unified compression/decompression algorithm designed for both 32-bit single-precision (float) and 64-bit double-precision (double) floating-point data. It also works on other data.

https://userweb.cs.txstate.edu/~burtscher/research/SPDPcompressor/

#### Plugin ID `32009` Information

See https://userweb.cs.txstate.edu/~burtscher/research/SPDP/H5Zspdp.c.

##### Contact

Martin Burtscher<br/>
Email: burtscher at txstate dot edu

---

### LPC-Rice <a name="lpc-rice"></a>

#### Filter Description
LPC-Rice is a fast lossless compression codec that employs Linear Predictive Coding together with Rice coding. It supports multi-threading and SSE2 vector instructions, enabling it to exceed compression and decompression speeds of 1 GB/s.

#### Plugin ID `32010` Information

https://sourceforge.net/projects/lpcrice/

##### Contact

Frans van den Bergh<br/>
Email: fvdbergh at csir dot co dot za

Derick Swanepoel<br/>
Email: dswanepoel at gmail dot com

---

### CCSDS-123 <a name="ccsds-123"></a>

#### Filter Description
CCSDS-123 is a multi-threaded HDF5 compression filter using the ESA CCSDS-123 implementation.

#### Plugin ID `32011` Information

https://sourceforge.net/projects/ccsds123-hdf-filter/

##### Contact

Frans van den Bergh<br/>
Email: fvdbergh at csir dot co dot za

Derick Swanepoel<br/>
Email: dswanepoel at gmail dot com

---

### JPEG-LS <a name="jpeg-ls"></a>

#### Filter Description
JPEG-LS is a multi-threaded HDF5 compression filter using the CharLS JPEG-LS implementation.

#### Plugin ID `32012` Information

https://sourceforge.net/projects/jpegls-hdf-filter/

##### Contact

Frans van den Bergh<br/>
Email: fvdbergh at csir dot co dot za

Derick Swanepoel<br/>
Email: dswanepoel at gmail dot com

---

### zfp <a name="zfp"></a>

#### Filter Description
zfp is a BSD licensed open source C++ library for compressed floating-point arrays that support very high throughput read and write random access. zfp was designed to achieve high compression ratios and, therefore, uses lossy but optionally error-bounded compression. Although bit-for-bit lossless compression is not always possible, zfp is usually accurate to within machine epsilon in near-lossless mode, and is often orders of magnitude more accurate and faster than other lossy compressors.

This plugin supports all 4 modes of the ZFP compression library: rate, accuracy, precision and expert. It supports 1, 2 and 3 dimensional datasets of single and double precision integer and floating point data. It can be applied to HDF5 datasets of more than 3 dimensions as long as no more than 3 dimensions of the chunking are of size greater than 1. For more information see: http://computing.llnl.gov/projects/floating-point-compression/.

#### Plugin ID `32013` Information

Number of `cd_values[]` parameters is six  (`cd_nelmts = 6`). The filter will transform (modify) their values after execution. The first parameter determines the function of the other five.

| `cd_values[]` | Description |
|---|---|
| `[0]` | Mode: `1` (rate), `2` (precision), `3` (accuracy), `4` (expert). |

| `cd_values[]` | `cd_values[0] = 1` | `cd_values[0] = 2` | `cd_values[0] = 3` | `cd_values[0] = 4` |
|---|---|---|---|---|
| `[1]` | `0` | `0` | `0` | `0` |
| `[2]` | `rateA` | `prec` | `accA` | `minbits` |
| `[3]` | `rateB` | _unused_ | `accB` | `maxbits` |
| `[4]` | `0` | `0` | `0` | `maxprec` |
| `[5]` | `0` | `0` | `0` | `minexp` |

When `cd_values[0] = 3`, expected floating-point accuracy parameter values:

| Floating-point accuracy | `accA` | `accB` |
|---|---|---|
| 1       | 0 | 1072693248 |
| 0.1     | 2576980378 |  1069128089 |
| 0.01    | 1202590843 |  1065646817 |
| 0.001   | 3539053052 |  1062232653 |
| 0.0001  | 3944497965 |  1058682594 |
| 1e-8    | 3794832442 |  1044740494 |
| 1e-11   | 3782829205 |  1034288511 |

`h5repack` examples for the `--filter` option:

* Default: `<objects list>:UD=32013,1,0,032008,0,0`
* Accuracy 0.001 mode: `<objects list>:UD=32013,0,6,3,0,3539053052,1062232653,0,0`

 Repositories:

* Upstream: https://github.com/LLNL/H5Z-ZFP
* Latest release: https://github.com/HDFGroup/hdf5_plugins/tree/master/ZFP

##### Contact

Mark Miller<br/>
Email: miller86 at llnl dot gov

Peter Lindstrom<br/>
Email: pl at llnl dot gov

---

### fpzip <a name="fpzip"></a>

#### Filter Description
fpzip is a library for lossless or lossy compression of 2D or 3D floating-point scalar fields. Although written in C++, fpzip has a C interface. fpzip was developed by Peter Lindstrom at LLNL.

http://computing.llnl.gov/projects/floating-point-compression/

#### Plugin ID `32014` Information

This plugin in the past used ID `258` and appeared in the Silo headers, but may not have been used in actual HDF5 files.

##### Contact

Peter Lindstrom<br/>
Email: pl at llnl dot gov

---

### Zstandard <a name="zstandard"></a>

#### Filter Description
Zstandard is a real-time compression algorithm that provides high compression
ratios. It offers a very wide range of compression / speed trade-offs, while
being backed by a very fast decoder.  The Zstandard library supports regular
compression levels from 1 up to `ZSTD_maxCLevel()`, which is currently 22.
Levels greater than 20 should be used with caution as they require more memory. The
library also offers negative compression levels, which extend the range of speed
vs. ratio preferences. The lower the level, the faster the speed at the cost of
compression. The Zstandard library is provided as open source software under a BSD license: https://github.com/facebook/zstd.

#### Plugin ID `32015` Information

Number of `cd_values[]` parameters is up to one (`cd_nelmts = 0` or `1`).

| `cd_values[]` | Description |
|---|---|
| `[0]` | Optional compression level, default is `3`. |

Repository: https://github.com/HDFGroup/hdf5_plugins/tree/master/ZSTD

##### Contact

Mark Kittisopikul<br/>
Email: kittisopikulm at janelia dot hhmi dot org<br/>
Github: [@mkitti](https://github.com/mkitti/)

Nathan Zimmerberg<br/>
Email: nzimmerberg at gmail dot com<br/>
Github: [@nhz2](https://github.com/nhz2)

---

### B³D <a name="b3d"></a>

#### Filter Description
B³D is a fast (~1 GB/s), GPU based image compression method, developed for light-microscopy applications. Alongside lossless compression, it offers a noise dependent lossy compression mode, where the loss can be tuned as a proportion of the inherent image noise (accounting for photon shot noise and camera read noise). It not only allows for fast compression during image, but can achieve compression ratios up 100.

#### Plugin ID `32016` Information

http://www.biorxiv.org/content/early/2017/07/21/164624

---

### SZ <a name="sz"></a>

Filter ID:

#### Filter Description
SZ is a fast and efficient error-bounded lossy compressor for floating-point data. It was developed for scientific applications producing large-scale HPC data sets. SZ supports C, Fortran, and Java and has been tested on Linux and Mac OS X.

For more information, see: https://collab.cels.anl.gov/display/ESR/SZ
GitHub: https://github.com/disheng222/SZ
License: https://www.mcs.anl.gov/~shdi/download/sz-download.html

#### Plugin ID `32017` Information

https://github.com/szcompressor/SZ/tree/master/hdf5-filter/H5Z-SZ

##### Contact

Sheng Di<br/>
Email: sdi1 at anl dot gov

Franck Cappello<br/>
Email: cappello at mcs dot anl dot gov

---

### FCIDECOMP <a name="fcidecomp"></a>

#### Filter Description
FCIDECOMP is a third-party compression filter used at EUMETSAT to compress netCDF-4 files. It is a codec implementing JPEG-LS using CharLS for satellite imagery.

#### Plugin ID `32018` Information

All software and documentation can be found at this link:
ftp://ftp.eumetsat.int/pub/OPS/out/test-data/Test-data-for-External-Users/MTG_FCI_L1c_Compressed-Datasets_and_Decompression-Plugin_April2017/Decompression_Plugin/

##### Contact

Dr. Daniel Lee<br/>
Email: daniel dot lee at eumetsat dot int

---

### JPEG <a name="jpeg"></a>

#### Filter Description
This is a lossy compression filter. It provides a user-specified "quality factor" to control the trade-off of size versus accuracy. Libjpeg library is available as a package for most Linux distributions, and the source code is available from https://www.ijg.org/.

#### Plugin ID `32019` Information

Only 8-bit unsigned data arrays are supported. Arrays must be either: 2D monochromatic [NumColumns, NumRows] or  3D RGB [3, NumColumns, NumRows].
Chunking must be set to the size of one entire image so the filter is called once for each image.

Number of `cd_values[]` parameters is 4 (`cd_nelmts = 4`).

| `cd_values[]` | Description |
|---|---|
| `[0]` | quality factor (1-100) |
| `[1]` | numColumns |
| `[2]` | numRows |
| `[3]` | `0` (Mono) or `1` (RGB) |

`h5repack` example for the `--filter` option: `<objects list>:UD=32019,0,4,<cd_values[0]>,<cd_values[1]>,<cd_values[2]>,<cd_values[3]>`.

Repository: https://github.com/HDFGroup/hdf5_plugins/tree/master/JPEG.

##### Contact

Mark Rivers<br/>
Email: rivers at cars dot uchicago dot edu

---

### VBZ <a name="vbz"></a>

#### Filter Description
Oxford Nanopore uses this filter specifically to compress raw DNA signal data (signed integer). To achieve this, it uses both:

streamvbyte (https://github.com/lemire/streamvbyte)

zstd  (https://github.com/facebook/zstd)

#### Plugin ID `32020` Information

https://github.com/nanoporetech/vbz_compression/tree/master/vbz_plugin

##### Contact

George Pimm

---

### FAPEC <a name="fapec"></a>

#### Filter Description

FAPEC is a versatile and efficient data compressor, initially designed for satellite payloads but later extended for ground applications. It relies on an outlier-resilient entropy coding core with similar ratios and speeds than CCSDS 121.0 (adaptive Rice).

FAPEC has a large variety of pre-processing stages and options: images (greyscale, colour, hyperspectral); time series or waveforms (including interleaving, e.g. for multidimensional or interleaved time series or tabular data); floating point (single+double precision); text (including LZW compression and our faster FAPECLZ); tabulated text (CSV); genomics (FastQ); geophysics (Kongsberg's water column datagrams); etc.

Most stages support samples of 8 to 24 bits (big/little endian, signed/unsigned), and lossless/lossy options. It can be extended with new, tailored pre-processing stages. It includes encryption options (AES-256 based on OpenSSL, and our own XXTEA implementation).

The FAPEC library and CLI run on Linux, Windows and Mac. The HDF5 user must request and install the library separately, allowing upgrades without requiring changes in HDF5 code.


https://www.dapcom.es/fapec/
https://www.dapcom.es/get-fapec/
https://www.dapcom.es/resources/FAPEC_EndUserLicenseAgreement.pdf

#### Plugin ID `32021` Information

None.

##### Contact

Jordi Portell i de Mora (DAPCOM Data Services S.L.)<br/>
Email: fapec at dapcom dot es

---

### BitGroom <a name="bitgroom"></a>

#### Filter Description

BitGroom is a lossy pre-compression filter for floating-point scientific data.
It reduces the stored precision of each value by zeroing out mantissa bits that
lie beyond a user-specified level of significance, producing output that
compresses substantially more efficiently while introducing only small, bounded
error.

The filter converts a user-specified number of significant decimal digits `NSD` into a corresponding count of mantissa bits worth retaining (`NSB`), and then discarding everything beyond that point. The conversion follows from the relationship between binary and decimal precision `NSB = ceil(NSD × log2(10)) ≈ NSD × 3.32`. For a 32-bit float with 23 mantissa bits, choosing `NSD = 3` yields approximately 10 bits to keep, leaving 13 to be zeroed. For `NSD = 5`, roughly 17 bits are kept and 6 are zeroed.

The discarded bits are not all set to the same value. Instead, they are zeroed on one value and set to one on the next, alternating throughout the dataset. This is a deliberate anti-bias measure: setting all discarded bits to zero would systematically nudge every value slightly downward in magnitude, producing a small but consistent negative offset across the dataset. By alternating, consecutive values are rounded in opposite directions, so the errors cancel over any ensemble of values and no net directional bias accumulates. The pattern also costs nothing in compression efficiency — long runs of all-zero bits and long runs of all-one bits are both highly compressible structures, so the lossless compressor handles either equally well.

The number of mantissa bits retained is computed once, at the start of processing, and applied uniformly to every value in the dataset regardless of its magnitude. Because IEEE 754 floating-point already uses the exponent to represent scale, retaining the same number of mantissa bits across all values preserves the same *relative* precision everywhere — the ratio of the rounding error to the value itself is approximately constant across the variable's full dynamic range. It means the precision guarantee is independent of the actual distribution of values in the data. The relative error introduced to any single value `V` is bounded by: `|𝜀| ≤ 0.5 × |V| × 2^(−NSB)`. This bound holds for every finite, non-fill-value element in the dataset. Special values — infinities, NaNs, and any value matching the dataset's fill value — are passed through unmodified.

The BitGroom quantization algorithm is documented in:

Zender, C. S. (2016), Bit Grooming: Statistically accurate precision-preserving quantization with compression, evaluated in the netCDF Operators (NCO, v4.4.8+), Geosci. Model Dev., 9, 3199-3211, doi:10.5194/gmd-9-3199-2016.

#### Plugin ID `32022` Information

The filter is documented and maintained in the Community Codec Repository (https://github.com/ccr/ccr).

##### Contact

Charlie Zender  (University of California, Irvine)

---

### Granular BitRound (GBR) <a name="gbr"></a>

#### Filter Description

Granular BitRound (GBR) is a lossy pre-compression filter for floating-point scientific data. It reduces the effective precision of each value to a level commensurate with the data's actual information content, producing output that compresses far more efficiently under subsequent lossless algorithms while introducing only controlled, bounded error.

GBR works by determining, **per dataset chunk**, the finest absolute precision that is worth preserving, and then rounding every value to the nearest multiple of that precision interval. Values that fall on the same multiple become identical at the bit level, and adjacent values that round to nearby multiples differ only in their low-order mantissa bits. Both effects create the repetition and structure that lossless compressors exploit.

The precision interval $\delta$ is derived from two inputs: the observed range of values in the chunk (the difference between the maximum and minimum) and a user-specified count of significant decimal digits `NSD` to retain: $\delta = (\texttt{chunk\\_max} - \texttt{chunk\\_min}) / 10^{NSD}$. Each value is then rounded to the nearest multiple of $\delta$ using round-half-to-even (banker's rounding), which ensures that rounding errors are symmetrically distributed around zero and do not accumulate a systematic bias across an ensemble of values. The absolute error introduced to any single value is: $|\epsilon| ≤ \delta / 2$.

This means the absolute uncertainty introduced to any value scales with the spread of the data around it. If a dataset's values all cluster in a narrow band the quantization interval is correspondingly fine, and very little precision is lost. If a different chunk of the same dataset shows a wider spread, the interval widens proportionally, always preserving exactly `NSD` decimal digits of resolution relative to the data's own dynamic range.

#### Plugin ID `32023` Information

This filter is documented, implemented, and maintained in the Community Codec Repository (https://github.com/ccr/ccr).

##### Contact

Charlie Zender  (University of California, Irvine)

---

### SZ3 <a name="sz3"></a>

#### Filter Description

SZ3 is a modular error-bounded lossy compression framework for scientific datasets. It allows users to customize their own compression pipeline to adapt to diverse datasets and user requirements. Compared with <a href="#sz">SZ2</a>, SZ3 has integrated a more effective prediction, such that its compression qualities/ratios are much higher than those of SZ2 in most cases.

#### Plugin ID `32024` Information

This plugin is documented, implemented, and maintained at: https://github.com/szcompressor/SZ3/tree/master/tools/H5Z-SZ3.

License: https://github.com/szcompressor/SZ3/blob/master/copyright-and-BSD-license.txt

##### Contact

Kai Zhao<br/>
Email: kzhao2 at fsu dot edu

Sheng Di<br/>
Email: sdi1 at anl dot gov

Franck Cappello<br/>
Email: cappello at mcs dot anl dot gov

---

### Delta-Rice <a name="delta-rice"></a>

#### Filter Description

Lossless compression algorithm based on Delta encoding and Rice coding optimized for digitized analog signals as signed 16-bit integers. Any other precision data is cast to 16-bit.

#### Plugin ID `32025` Information

Number of `cd_values[]` parameters is up to 3 (`cd_nelmts` values: `0`, `1`, `2`, `3`). Default values are used when no parameters.

| `cd_values[]` | Description |
|---|---|
| `[0]` | Tuning parameter. Default: `8`. |
| `[1]` | Waveform length. Default: `-1`. |
| `[2]` | Filter length. Default: `2`. This parameter determines the number of additional `cd_values[]` but they are not specified in the current plugin implementation. |

`h5repack` example for the `--filter` option: `<objects list>:UD=32025,0,2,<cd_values[0]>,<cd_values[1]>`.

This filter is documented, implemented, and maintained at: https://gitlab.com/dgma224/deltarice.

##### Contact

David Mathews<br/>
Email: david dot mathews dot 1994 at gmail dot com

---

### Blosc2 <a name="blosc2"></a>

#### Filter Description

Blosc2 is a high-performance compressor optimized for binary data (e.g., floating-point numbers, integers and booleans). It has been designed to transmit data to the processor cache faster than the traditional, non-compressed, direct memory fetch approach via a memcpy() OS call. Blosc's main goal is not just to reduce the size of large datasets on disk or in memory but also to accelerate memory-bound computations.

C-Blosc2 is the new major version of C-Blosc, and tries hard to be backward compatible with both the C-Blosc1 API and its in-memory format.

Blosc project: https://www.blosc.org<br/>
C-Blosc2 docs: https://www.blosc.org/c-blosc2/c-blosc2.html<br/>
License: https://github.com/Blosc/c-blosc2/blob/main/LICENSE.txt

#### Plugin ID `32026` Information

Number of `cd_values[]` parameters is up to 7. First four parameters are reserved.

| `cd_values[]` | Description |
|---|---|
| `[0]` | Plugin revision number. (reserved) |
| `[1]` | Unused. (reserved) |
| `[2]` | Datatype size in bytes. (reserved) |
| `[3]` | Chunk size in bytes. (reserved) |
| `[4]` | `0` (no compression) through `9` (maximum compression). (optional) |
| `[5]` | `0` (no shuffle), `1` (byte-wise shuffle), `2` (bit-wise shuffle). (optional) |
| `[6]` | `0` (BLOSCLZ, default), `1` (LZ4), `2` (LZ4HC), `4` (ZLIB), `5` (ZSTD). (optional) |
| `[7]` | Chunk rank. (optional) |
| `[8]` and beyond | If the chunk rank is specified, the rest of the `cd_values[]` are chunk dimensions. |

Repository: https://github.com/HDFGroup/hdf5_plugins/tree/master/BLOSC2.

##### Contact

Francesc Alted<br/>
Email: faltet at gmail dot org (BDFL for the Blosc project)

---

### FLAC <a name="flac"></a>

Filter ID: `32027`

#### Filter Description

FLAC is an audio compression filter in HDF5. (Our ultimate goal is to use it via h5py in the hdf5plugin library: https://github.com/silx-kit/hdf5plugin). The FLAC filter is open source: https://github.com/xiph/flac and libFLAC has BSD-like license: https://github.com/xiph/flac/blob/master/CONTRIBUTING.md.

#### Plugin ID `32027` Information

None.

##### Contact

Laurie Stephey<br/>
Email: lastephey at lbl dot gov

---

### SPERR <a name="sperr"></a>

#### Filter Description

SPERR is a wavelet-based lossy compressor for 2D, 3D, and 4D floating-point scientific data. It achieves one of the best compression ratios given a user-prescribed error tolerance (i.e., maximum point-wise error). SPERR also supports two distinctive decoding modes, namely "flexible-rate decoding" and "multi-resolution decoding," that facilitate data analysis with various constraints. More details are available on SPERR Github repository: https://github.com/NCAR/SPERR.

#### Plugin ID `32028` Information

Number of `cd_values[]` parameters is up to 4 (`cd_nelmts <= 4`).

| `cd_values[]` | Description |
|---|---|
| `[0]` | Compression mode, quality. (mandatory) |
| `[1]` | Missing value mode: `0` (no missing value), `1` (any `NAN` is a missing value), `2` (any value where `abs(value) >= 1e35` is a missing value), `3` (use a single 32-bit float as the missing value; **not implemented**), `4` (use a single 64-bit double as the missing value; **not implemented**). (optional) |
| `[2]` | 32-bit float to use as missing value when `cd_values[1] = 3`. (optional) |
| `[3]` | 64-bit float to use as missing value when `cd_values[1] = 4`.. (optional) |

Repository : https://github.com/NCAR/H5Z-SPERR

##### Contact
Samuel Li<br/>
Email: shaomeng at ucar dot edu

---

### TERSE/PROLIX (TRPX) <a name="trpx"></a>

Filter ID:

#### Filter Description

A new compression algorithm (https://www.ncbi.nlm.nih.gov/pmc/articles/PMC10626653/), which is specifically tailored for the lossless and fast compression of the diffraction data.

GitHub repo of the algorithm: https://github.com/Senikm/trpx

#### Plugin ID `32029` Information

None.

##### Contact
Jan Pieter Abrahams<br/>
Email: jp.abrahams at unibas dot ch

Senik Matinyan<br/>
Email: senik.matinyan at unibas dot ch

---

### FFMPEG <a name="ffmpeg"></a>

#### Filter Description

A lossy compression filter based on ffmpeg video library.

#### Plugin ID `32030` Information

https://github.com/Cai-Lab-at-University-of-Michigan/ffmpeg_HDF5_filter

License: Under MIT License

##### Contact
Cai Lab at University of Michigan: https://www.cai-lab.org

---

### JPEG2000 <a name="jpeg2000"></a>

#### Filter Description

JPEG2000 is the Swiss Army knife of image codecs. It supports lossy and lossless coding, up to 16384 components, bit depth up to 38 bits/sample, terapixel images, resolution and quality scalability, progressive decoding and sub-frame latency, region-of-interest accessibility, non-iterative optimal rate control, discontinuous media such as optical flow data and stereo disparity maps.

#### Plugin ID `32031` Information

https://github.com/hmaarrfk/hdf5_jpeg2000/

##### Contact
Mark Harfouche
mark dot harfouche at gmail dot com

#### Plugin ID `32033` <a name="htj2k"></a>

[High Throughput JPEG 2000 (HTJ2K)](https://jpeg.org/jpeg2000/htj2k.html) is an addition to the JPEG 2000 family of International Standards developed by JPEG Committee (ISO/IEC JTC 1/SC 29/WG 1).
HTJ2K brings an order of magnitude increase in throughput to JPEG 2000 at the expense of slightly reduced coding efficiency.
Plugin features:

* Bare high-throughput JPEG2000 codestream.
* Lossless compression only. For lossy compression use an HTJ2K library and write the chunk directly with `H5Dwrite_chunk`.
* Limited support of datatypes to ensure different HTJ2K libraries can read the chunks: `int8`, `uint8`, `int16`, `uint16`.
* Chunk shapes with at most 3 non-unity dimensions.
* Limited JPEG2000 "components" support: For chunks with 3 non-unity dimensions, the last non-unity dimension must be 3.
* Not limited to a particular HTJ2K implementation.

Plugin's `cd_values[]` are described at https://github.com/silx-kit/h5z-htj2k#filter-cd_values.

Repository: https://github.com/silx-kit/h5z-htj2k.

##### Contact

https://github.com/silx-kit/h5z-htj2k

---

### BitRound <a name="bitround"></a>

#### Filter Description

BitRound is a lossy pre-compression filter for floating-point scientific data. It reduces the effective precision of each value to a level commensurate with the data's actual information content, producing output that compresses far more efficiently under subsequent lossless algorithms while introducing only controlled, bounded error.

BitRound works by operating directly on the IEEE 754 bit representation of each value, independent of any chunk-level statistics. It retains a fixed number of leading mantissa bits and clears every trailing mantissa bit to zero. Values whose high-order bits already agree become identical once their low-order bits are zeroed, and adjacent values that round to the same retained bit pattern collapse to a single bit string. Both effects create the long runs of zero bits and repeated byte patterns that lossless compressors exploit.

The user specifies the number of significant mantissa bits to keep, `NSB`. Every value in the dataset is treated identically: the filter rounds to nearest at that bit boundary by adding a half-ulp and then clearing the trailing mantissa bits (an integer "add-and-shave", with ties rounded away from zero). Because the mantissa encodes the significand relative to each value's own exponent, the error introduced is *relative* rather than absolute: the maximum relative error for any single value is $|\epsilon| / |x| ≤ 2^{-(NSB+1)}$. Users who prefer to specify precision in decimal terms can convert a target of `NSD` significant decimal digits via $NSB = \lceil NSD \cdot \log_2 10 \rceil ≈ \lceil 3.32 \cdot NSD \rceil$.

This means the relative uncertainty introduced to any value is fixed in advance and uniform across the entire dataset, regardless of local dynamic range. A large value and a small value retain the same number of significant bits and therefore the same relative precision, while their absolute errors differ in proportion to their magnitudes. BitRound never inspects the minimum or maximum of a chunk; the precision it preserves does not adapt to the spread of the surrounding data, always retaining exactly `NSB` significant mantissa bits of resolution relative to each value's own magnitude.

The algorithm paper: Klöwer M, Razinger M, Dominguez JJ, Düben PD, Palmer TN. "Compressing atmospheric data into its real information content." *Nat. Comput. Sci.* **1**(11), 713–724 (2021). [doi:10.1038/s43588-021-00156-2](https://doi.org/10.1038/s43588-021-00156-2)

#### Plugin ID `32032` Information

| `cd_values[]` | Description |
|---|---|
| `[0]` | **NSB** — number of significant mantissa bits to retain. The only user-facing parameter. **mandatory** |
| `[1]` | Datum size in bytes — `4` (float32) or `8` (float64). **internal use, reserved** |
| `[2]` | Flag: whether a fill value is defined (`0` = no, `1` = yes). Tells the encode loop whether slot `[3]`/`[4]` holds a meaningful sentinel to skip. **internal use, reserved** |
| `[3]` | Raw fill value bytes, low 32 bits. For float32 the value fits in `[3]` alone; for float64 it spans `[3]`+`[4]`. **internal use, reserved** |
| `[4]` | Raw fill value bytes, high 32 bits. **internal use, reserved** |

Repository: https://github.com/HDFGroup/hdf5_plugins/tree/master/BITROUND

##### Contact

HDF Group Helpdesk<br>
help at hdfgroup dot org

---

### Phidelity Sci <a name="phidelity-sci"></a>

#### Filter Description

Phidelity Sci compresses `float32` and `float64` data under one of three contracts chosen by the user: a guaranteed maximum absolute error, a guaranteed maximum relative error, or lossless (bit-exact) storage. Chunks of one to three dimensions are supported.

Filter properties:

* Every compressed chunk carries checksums. A damaged chunk is rejected rather than decoded incorrectly.
* The compressed format is frozen and versioned. A newer decoder reads every earlier format version.
* Output does not depend on the number of threads used to produce it.
* Chunks the filter cannot handle, such as those of a non-floating-point datatype, are stored unfiltered. With the filter marked optional, a chunk that compression would enlarge is also stored raw.

More information: https://www.deep-phi.com/en/scientific.

#### Plugin ID `32034` Information

The user sets the first four `cd_values[]`; the filter's `set_local` callback completes them to nine.

| `cd_values[]` | Description |
|---|---|
| `[0]` | `cd_values[]` parameters definition version. Must be 1. This is the version of the `cd_values` layout only, independent of the compressed format version, which is stored in each compressed chunk. **User-set, mandatory.** |
| `[1]` | Flags word: selects the contract (maximum absolute error, maximum relative error, or lossless) and the encoder setting. **User-set, mandatory.**<br/>- Bits 0–7: encoder setting — `0` = fast (default), `1` = size (smaller output, slower encoding); <br/>- Bits 8–9: contract — `0` = maximum absolute error, `1` = lossless (bit-exact), `2` = maximum relative error;<br/>- Bits 10–31: reserved, must be `0`.|
| `[2]` | Error bound, low 32 bits of the IEEE 754 64-bit floating-point value (absolute, or relative to each value depending on the contract). Ignored in lossless mode. **User-set, mandatory.** |
| `[3]` | Error bound, high 32 bits of the IEEE 754 64-bit floating-point value (absolute, or relative to each value depending on the contract). Ignored in lossless mode. **User-set, mandatory.** |
| `[4]` | Chunk element datatype: `0` = float32; `1` = float64; `255` = datatype not handled by the filter. **Set by `set_local`.** |
| `[5]` | Number of chunk dimensions, 1 to 3. **Set by `set_local`.** |
| `[6]` up to `[8]` | Chunk dimensions, one value per dimension given in `[5]`. **Set by `set_local`.** |

If the filter is optional, chunks are stored unfiltered when the filter does not support the datatype or when compression would enlarge them. If the filter is mandatory, the dataset creation or the write fails instead.

The plugin is distributed in binary form only, under a proprietary license. There is no public source repository. Binaries are available from the maintainer on request. A separate read-only plugin, which decompresses but does not compress, may be freely redistributed in unmodified binary form so that data written with this filter remains readable.

The plugin unique name registered with the HDF5 library (the `name` field of its `H5Z_class2_t`) is `phidelity_sci`.

##### `h5repack` Examples

* Absolute error `<= 1e-4`, fast setting:

        h5repack -f UD=32034,0,4,1,0,3944497965,1058682594 in.h5 out.h5

* Lossless:

        h5repack -f UD=32034,0,4,1,256,0,0 in.h5 out.h5

* Relative error `<= 1e-3`, size setting:

        h5repack -f UD=32034,0,4,1,513,3539053052,1062232653 in.h5 out.h5

##### Contact

Sébastien Philippe, Deep Phi<br/>
Email: dondenathea at gmail dot com<br/>
Web: https://www.deep-phi.com

---

### MANS <a name="mans"></a>

#### Filter Description

MANS is a lossless compressor for multi-byte unsigned integer data, aimed at detector data and other scientific integer data. It first applies Adaptive Data Mapping (ADM), which maps unsigned 16-bit and 32-bit integers to 8-bit symbols, and then entropy-codes those symbols with asymmetric numeral systems (ANS).

Filter properties:

* Lossless (bit-exact) only. Both the encoder and the decoder are supported.
* Limited to chunked datasets of unsigned 16-bit and unsigned 32-bit integers. The filter's `can_apply` callback rejects every other datatype.
* Two modes, selected by the user:

    * P-mode pairs ADM with a parallel ANS coder and is the portable mode
    * R-mode pairs ADM with FSE and reaches a higher compression ratio

* Mapping geometry of one to three dimensions. For chunks with more than three dimensions, the third and later dimensions are multiplied into the third mapping dimension.
* Thread counts for the ADM stage are not user-facing. They are chosen by the `set_local` callback from an autotuning table and default to `32`.
* Every compressed chunk starts with a 40-byte header that records the codec, the mode, the raw byte length and the geometry used for that chunk.

The algorithm paper: Huang W, Yang J, Yin S, Li H, Gu Y, Liu Z, Jing X, Wei Z, Fu S, Hu H, Tan G, Tao D. "MANS: Efficient and Portable ANS Encoding for Multi-Byte Integer Data on CPUs and GPUs." In *Proceedings of the International Conference for High Performance Computing, Networking, Storage and Analysis* (SC '25), 1299–1314 (2025). [doi:10.1145/3712285.3759825](https://doi.org/10.1145/3712285.3759825)

Repository: https://github.com/hpdps-group/MANS.

#### Plugin ID `32035` Information

The user sets a single value (`cd_nelmts` is `1`). The plugin's `set_local` callback then replaces it with the ten values that are stored in the plugin pipeline.

User-set parameter (**mandatory**):

| `cd_values[]` | Description |
|---|---|
| `[0]` | Mode:<br/>`0` = P-mode (ADM followed by a parallel ANS coder; the portable mode)<br/>`1` = R-mode (ADM followed by FSE; higher compression ratio) |

Parameters stored in the plugin pipeline by `set_local`:

| `cd_values[]` | Description |
|---|---|
| `[0]` | Backend the plugin encodes with. The plugin always writes `0` (CPU). |
| `[1]` | Chunk element datatype: `0` = unsigned 16-bit; `1` = unsigned 32-bit. |
| `[2]` | Thread count used by the ADM stage when compressing. Taken from an autotuning table, `32` by default. |
| `[3]` | Thread count used by the ADM stage when decompressing. Taken from an autotuning table, `32` by default. |
| `[4]` | Mode, the user-set value from the table above. |
| `[5]` | Number of mapping dimensions, 1 to 3. |
| `[6]` to `[8]` | Chunk dimensions `nx`, `ny`, `nz`, one value per dimension given in `[5]`. Unused dimensions are `0`. For chunks with more than three dimensions, the third and later dimensions are multiplied into `nz`. |
| `[9]` | Number of elements in a chunk. |

The plugin unique name registered with the HDF5 library (the `name` field of its `H5Z_class2_t`) is `h5z-mans`.

Plugin source and documentation: https://github.com/hpdps-group/MANS/tree/main/tools/H5Z-MANS.

License: BSD 3-Clause, https://github.com/hpdps-group/MANS/blob/main/LICENSE.

##### `h5repack` Example

* R-mode:

        h5repack -f UD=32035,0,1,1 in.h5 out.h5

##### Contact

Haoxu Li<br/>
Email: lihaoxu21 at mails dot ucas dot ac dot cn<br/>
GitHub: [@LiHaoxu](https://github.com/LiHaoxu)
