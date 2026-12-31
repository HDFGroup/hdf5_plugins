/*
 * Pcodec (pco) HDF5 filter
 *
 * Pcodec is a lossless codec for numerical sequences (integers and floats).
 * See https://github.com/pcodec/pcodec. This filter calls the C bindings
 * (the `cpcodec` crate, pco_c/ in the pcodec repository).
 *
 * Each compressed chunk is a pcodec "standalone" file, so a chunk read out
 * with H5Dread_chunk can be decompressed by any pcodec implementation. If the
 * axis parameter is above 0, the values come out in the reordered (transposed)
 * order, with the chosen chunk dimension moved last, and the caller has to
 * restore the original order.
 *
 * cd_values layout (7 + chunk rank values after set_local):
 *   [0] compression level, 0-12 (default 8).                 User-set, optional.
 *   [1] max elements per pcodec page, 0 = library default,   User-set, optional.
 *       at most 2^24.
 *   [2] axis to compress along: 0 = the chunk as stored      User-set, optional.
 *       (C order, default); k > 0 = make chunk dimension
 *       k-1 the contiguous one before compressing. For
 *       (time, channel) data, 1 compresses each channel's
 *       samples as one run.
 *   [3] filter format revision (currently 1).                Set by set_local.
 *   [4] pcodec dtype code (PCO_TYPE_* in cpcodec.h):         Set by set_local.
 *       1 = u32, 2 = u64, 3 = i32, 4 = i64, 5 = f32,
 *       6 = f64, 7 = u16, 8 = i16, 9 = f16, 10 = u8,
 *       11 = i8.
 *   [5] dataset byte order: 0 = little, 1 = big endian.      Set by set_local.
 *   [6] chunk rank (number of dimensions).                   Set by set_local.
 *   [7...] chunk dimensions, slowest-varying first.          Set by set_local.
 *
 * The element size is not stored; the pcodec dtype code implies it.
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "H5PLextern.h"

#include "cpcodec.h"

/* Identifier registered with The HDF Group */
#ifndef H5Z_FILTER_PCODEC
#define H5Z_FILTER_PCODEC 32036
#endif

#define H5Z_PCODEC_FORMAT_REV    1
#define H5Z_PCODEC_NUSER         3 /* user-settable values */
#define H5Z_PCODEC_NFIXED        7 /* values before the chunk dimensions */
#define H5Z_PCODEC_MAX_NPARAMS   (H5Z_PCODEC_NFIXED + H5S_MAX_RANK)
#define H5Z_PCODEC_DEFAULT_LEVEL 8
#define H5Z_PCODEC_MAX_LEVEL     12
#define H5Z_PCODEC_DEFAULT_PAGE  262144u   /* 2^18, used when cd_values[1] is 0 */
#define H5Z_PCODEC_MAX_PAGE      16777216u /* 2^24, most elements pcodec allows in one page */

#define PUSH_ERR(func, minor, str)                                                                           \
    H5Epush(H5E_DEFAULT, __FILE__, func, __LINE__, H5E_ERR_CLS, H5E_PLINE, minor, str)
#define PUSH_ERR2(func, minor, str, arg)                                                                     \
    H5Epush(H5E_DEFAULT, __FILE__, func, __LINE__, H5E_ERR_CLS, H5E_PLINE, minor, str, arg)

static htri_t H5Z_pcodec_can_apply(hid_t dcpl_id, hid_t type_id, hid_t space_id);
static herr_t H5Z_pcodec_set_local(hid_t dcpl_id, hid_t type_id, hid_t space_id);
static size_t H5Z_filter_pcodec(unsigned int flags, size_t cd_nelmts, const unsigned int cd_values[],
                                size_t nbytes, size_t *buf_size, void **buf);

#define H5Z_PCODEC_NAME                                                                                      \
    "HDF5 pcodec filter; see https://github.com/HDFGroup/hdf5_plugins/blob/master/docs/"                     \
    "RegisteredFilterPlugins.md"

#if H5_VERSION_GE(2, 3, 0)
static const H5Z_class3_t H5Z_PCODEC[1] = {{
    H5Z_CLASS_T_VERS_3,
    (H5Z_filter_t)H5Z_FILTER_PCODEC,
#ifdef FILTER_DECODE_ONLY
    0,
#else
    1,
#endif
    1,
    H5Z_PCODEC_NAME,
    (H5Z_can_apply_func_t)H5Z_pcodec_can_apply,
    (H5Z_set_local_func_t)H5Z_pcodec_set_local,
    (H5Z_func_t)H5Z_filter_pcodec,
    H5Z_FEAT_FILTER_THREADSAFE | H5Z_FEAT_FILTER_NO_H5_CALLS,
}};
#else
static const H5Z_class2_t H5Z_PCODEC[1] = {{
    H5Z_CLASS_T_VERS,
    (H5Z_filter_t)H5Z_FILTER_PCODEC,
#ifdef FILTER_DECODE_ONLY
    0,
#else
    1,
#endif
    1,
    H5Z_PCODEC_NAME,
    (H5Z_can_apply_func_t)H5Z_pcodec_can_apply,
    (H5Z_set_local_func_t)H5Z_pcodec_set_local,
    (H5Z_func_t)H5Z_filter_pcodec,
}};
#endif

H5PL_type_t
H5PLget_plugin_type(void)
{
    return H5PL_TYPE_FILTER;
}

const void *
H5PLget_plugin_info(void)
{
    return H5Z_PCODEC;
}

/* Element size in bytes of a pcodec dtype code; 0 if the code is unknown. */
static size_t
pcodec_dtype_size(unsigned char dtype)
{
    switch (dtype) {
        case PCO_TYPE_U8:
        case PCO_TYPE_I8:
            return 1;
        case PCO_TYPE_U16:
        case PCO_TYPE_I16:
        case PCO_TYPE_F16:
            return 2;
        case PCO_TYPE_U32:
        case PCO_TYPE_I32:
        case PCO_TYPE_F32:
            return 4;
        case PCO_TYPE_U64:
        case PCO_TYPE_I64:
        case PCO_TYPE_F64:
            return 8;
        default:
            return 0;
    }
}

/* Name of a PcoError value, for error messages. */
static const char *
pcodec_error_name(enum PcoError err)
{
    switch (err) {
        case PcoSuccess:
            return "PcoSuccess";
        case PcoInvalidType:
            return "PcoInvalidType";
        case PcoCompressionError:
            return "PcoCompressionError";
        case PcoDecompressionError:
            return "PcoDecompressionError";
        default:
            return "unknown error";
    }
}

/* Map an HDF5 datatype to a pcodec dtype code; 0 if unsupported. Types with
 * padding bits, or floats that are not standard IEEE 754, are unsupported: their
 * bytes would not be the values that the dtype code says they are. */
static unsigned char
pcodec_dtype_from_h5(hid_t type_id, size_t *elsize)
{
    H5T_class_t cls  = H5Tget_class(type_id);
    size_t      size = H5Tget_size(type_id);

    *elsize = size;
    if (cls != H5T_INTEGER && cls != H5T_FLOAT)
        return 0;
    if (H5Tget_precision(type_id) != size * 8 || H5Tget_offset(type_id) != 0)
        return 0;
    if (cls == H5T_INTEGER) {
        H5T_sign_t sign = H5Tget_sign(type_id);
        int        is_signed;

        if (sign == H5T_SGN_ERROR)
            return 0;
        is_signed = (sign == H5T_SGN_2);
        switch (size) {
            case 1:
                return is_signed ? PCO_TYPE_I8 : PCO_TYPE_U8;
            case 2:
                return is_signed ? PCO_TYPE_I16 : PCO_TYPE_U16;
            case 4:
                return is_signed ? PCO_TYPE_I32 : PCO_TYPE_U32;
            case 8:
                return is_signed ? PCO_TYPE_I64 : PCO_TYPE_U64;
            default:
                return 0;
        }
    }
    if (cls == H5T_FLOAT) {
        size_t spos, epos, esize, mpos, msize, ebias;

        if (H5Tget_fields(type_id, &spos, &epos, &esize, &mpos, &msize) < 0)
            return 0;
        if (H5Tget_norm(type_id) != H5T_NORM_IMPLIED)
            return 0;
        ebias = H5Tget_ebias(type_id);
        /* Only IEEE 754 binary16/32/64 layouts */
        if (size == 2 && spos == 15 && epos == 10 && esize == 5 && mpos == 0 && msize == 10 && ebias == 15)
            return PCO_TYPE_F16;
        if (size == 4 && spos == 31 && epos == 23 && esize == 8 && mpos == 0 && msize == 23 && ebias == 127)
            return PCO_TYPE_F32;
        if (size == 8 && spos == 63 && epos == 52 && esize == 11 && mpos == 0 && msize == 52 && ebias == 1023)
            return PCO_TYPE_F64;
    }
    return 0;
}

static htri_t
H5Z_pcodec_can_apply(hid_t dcpl_id, hid_t type_id, hid_t space_id)
{
    size_t      elsize;
    H5T_order_t order;

    (void)dcpl_id;
    (void)space_id;

    if (pcodec_dtype_from_h5(type_id, &elsize) == 0) {
        PUSH_ERR("H5Z_pcodec_can_apply", H5E_BADTYPE,
                 "pcodec filter supports only 8/16/32/64-bit integers without padding bits and "
                 "IEEE 754 16/32/64-bit floats");
        return 0;
    }
    order = H5Tget_order(type_id);
    if (elsize > 1 && order != H5T_ORDER_LE && order != H5T_ORDER_BE) {
        PUSH_ERR("H5Z_pcodec_can_apply", H5E_BADTYPE, "pcodec filter needs little or big endian data");
        return 0;
    }
    return 1;
}

static herr_t
H5Z_pcodec_set_local(hid_t dcpl_id, hid_t type_id, hid_t space_id)
{
    unsigned int  flags;
    size_t        nelmts = H5Z_PCODEC_MAX_NPARAMS;
    unsigned int  values[H5Z_PCODEC_MAX_NPARAMS];
    unsigned int  out[H5Z_PCODEC_MAX_NPARAMS];
    hsize_t       chunk_dims[H5S_MAX_RANK];
    int           ndims, i;
    size_t        elsize;
    unsigned char dtype;

    (void)space_id;

    memset(values, 0, sizeof(values));
    if (H5Pget_filter_by_id2(dcpl_id, H5Z_FILTER_PCODEC, &flags, &nelmts, values, 0, NULL, NULL) < 0) {
        PUSH_ERR("H5Z_pcodec_set_local", H5E_CANTGET, "can't get pcodec filter parameters");
        return -1;
    }

    if ((ndims = H5Pget_chunk(dcpl_id, H5S_MAX_RANK, chunk_dims)) <= 0) {
        PUSH_ERR("H5Z_pcodec_set_local", H5E_CANTGET, "pcodec filter needs a chunked dataset");
        return -1;
    }

    if (0 == (dtype = pcodec_dtype_from_h5(type_id, &elsize))) {
        PUSH_ERR("H5Z_pcodec_set_local", H5E_BADTYPE, "unsupported datatype for pcodec filter");
        return -1;
    }

    out[0] = (nelmts > 0) ? values[0] : H5Z_PCODEC_DEFAULT_LEVEL;
    if (out[0] > H5Z_PCODEC_MAX_LEVEL)
        out[0] = H5Z_PCODEC_MAX_LEVEL;
    out[1] = (nelmts > 1) ? values[1] : 0;
    if (out[1] > H5Z_PCODEC_MAX_PAGE) {
        PUSH_ERR("H5Z_pcodec_set_local", H5E_BADVALUE, "pcodec page size is larger than 2^24 elements");
        return -1;
    }
    out[2] = (nelmts > 2) ? values[2] : 0;
    if (out[2] > (unsigned int)ndims) {
        PUSH_ERR("H5Z_pcodec_set_local", H5E_BADVALUE,
                 "pcodec axis parameter is larger than the number of chunk dimensions");
        return -1;
    }
    out[3] = H5Z_PCODEC_FORMAT_REV;
    out[4] = dtype;
    out[5] = (elsize > 1 && H5Tget_order(type_id) == H5T_ORDER_BE) ? 1 : 0;
    out[6] = (unsigned int)ndims;
    for (i = 0; i < ndims; i++) {
        /* HDF5 2.x allows larger chunk dimensions, but cd_values are 32-bit */
        if (chunk_dims[i] > UINT32_MAX) {
            PUSH_ERR("H5Z_pcodec_set_local", H5E_BADVALUE,
                     "pcodec filter needs chunk dimensions smaller than 2^32");
            return -1;
        }
        out[H5Z_PCODEC_NFIXED + i] = (unsigned int)chunk_dims[i];
    }

    if (H5Pmodify_filter(dcpl_id, H5Z_FILTER_PCODEC, flags, (size_t)(H5Z_PCODEC_NFIXED + ndims), out) < 0) {
        PUSH_ERR("H5Z_pcodec_set_local", H5E_CANTSET, "can't set pcodec filter parameters");
        return -1;
    }
    return 0;
}

static int
host_is_big_endian(void)
{
    const uint16_t one = 1;
    return *(const unsigned char *)&one == 0;
}

static void
byteswap_inplace(void *data, size_t n, size_t elsize)
{
    unsigned char *p = (unsigned char *)data;
    size_t         i, j;

    if (elsize <= 1)
        return;
    for (i = 0; i < n; i++, p += elsize)
        for (j = 0; j < elsize / 2; j++) {
            unsigned char t   = p[j];
            p[j]              = p[elsize - 1 - j];
            p[elsize - 1 - j] = t;
        }
}

/* Treat src as `outer` slabs of rows x cols elements and write each slab
 * transposed (cols x rows) to dst. Moving chunk dimension k to the end is
 * this with outer = product of dims before k, rows = dims[k] and cols =
 * product of dims after k; the inverse swaps rows and cols.
 *
 * When the destination row stride (rows * sizeof(T)) is a multiple of 2 KiB,
 * direct strided writes collide on the same L1D cache sets and can drop
 * 5-8x on power-of-2 shapes such as (4096, 64) or (8192, 64). Stage those
 * shapes through a padded 16x17 stack tile (~2.1 KiB max) in a separate
 * helper so the direct path keeps its tight register allocation and avoids
 * doubling L1 traffic on non-aliasing shapes (e.g. (32, 190, 228) float64
 * with axis=1). Callers always pass disjoint src/dst buffers. */
#if defined(_MSC_VER)
#define PCODEC_RESTRICT __restrict
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
#define PCODEC_RESTRICT restrict
#else
#define PCODEC_RESTRICT
#endif

#define PCODEC_TILE        32
#define PCODEC_ALIAS_TILE  16
#define PCODEC_ALIAS_BYTES 2048

#define PCODEC_DEFINE_TRANSPOSE(T, SUFFIX)                                                                   \
    static void transpose_direct_##SUFFIX(const T *PCODEC_RESTRICT s, T *PCODEC_RESTRICT d, size_t outer,    \
                                          size_t rows, size_t cols)                                          \
    {                                                                                                        \
        size_t o, r0, c0, r, c;                                                                              \
        for (o = 0; o < outer; o++, s += rows * cols, d += rows * cols)                                      \
            for (r0 = 0; r0 < rows; r0 += PCODEC_TILE)                                                       \
                for (c0 = 0; c0 < cols; c0 += PCODEC_TILE) {                                                 \
                    size_t r1 = r0 + PCODEC_TILE < rows ? r0 + PCODEC_TILE : rows;                           \
                    size_t c1 = c0 + PCODEC_TILE < cols ? c0 + PCODEC_TILE : cols;                           \
                    for (r = r0; r < r1; r++)                                                                \
                        for (c = c0; c < c1; c++)                                                            \
                            d[c * rows + r] = s[r * cols + c];                                               \
                }                                                                                            \
    }                                                                                                        \
    static void transpose_tiled_##SUFFIX(const T *PCODEC_RESTRICT s, T *PCODEC_RESTRICT d, size_t outer,     \
                                         size_t rows, size_t cols)                                           \
    {                                                                                                        \
        T      tile[PCODEC_ALIAS_TILE][PCODEC_ALIAS_TILE + 1];                                               \
        size_t o, r0, c0, r, c;                                                                              \
        for (o = 0; o < outer; o++, s += rows * cols, d += rows * cols)                                      \
            for (c0 = 0; c0 < cols; c0 += PCODEC_ALIAS_TILE) {                                               \
                size_t nc = c0 + PCODEC_ALIAS_TILE <= cols ? PCODEC_ALIAS_TILE : cols - c0;                  \
                for (r0 = 0; r0 < rows; r0 += PCODEC_ALIAS_TILE) {                                           \
                    size_t nr = r0 + PCODEC_ALIAS_TILE <= rows ? PCODEC_ALIAS_TILE : rows - r0;              \
                    for (r = 0; r < nr; r++) {                                                               \
                        const T *sr = s + (r0 + r) * cols + c0;                                              \
                        for (c = 0; c < nc; c++)                                                             \
                            tile[c][r] = sr[c];                                                              \
                    }                                                                                        \
                    for (c = 0; c < nc; c++)                                                                 \
                        memcpy(d + (c0 + c) * rows + r0, tile[c], nr * sizeof(T));                           \
                }                                                                                            \
            }                                                                                                \
    }

PCODEC_DEFINE_TRANSPOSE(uint8_t, u8)
PCODEC_DEFINE_TRANSPOSE(uint16_t, u16)
PCODEC_DEFINE_TRANSPOSE(uint32_t, u32)
PCODEC_DEFINE_TRANSPOSE(uint64_t, u64)

static void
transpose_slabs(const void *src, void *dst, size_t outer, size_t rows, size_t cols, size_t elsize)
{
    int alias = (cols >= 8 && ((rows * elsize) & (PCODEC_ALIAS_BYTES - 1)) == 0);

    switch (elsize) {
        case 1:
            if (alias)
                transpose_tiled_u8((const uint8_t *)src, (uint8_t *)dst, outer, rows, cols);
            else
                transpose_direct_u8((const uint8_t *)src, (uint8_t *)dst, outer, rows, cols);
            break;
        case 2:
            if (alias)
                transpose_tiled_u16((const uint16_t *)src, (uint16_t *)dst, outer, rows, cols);
            else
                transpose_direct_u16((const uint16_t *)src, (uint16_t *)dst, outer, rows, cols);
            break;
        case 4:
            if (alias)
                transpose_tiled_u32((const uint32_t *)src, (uint32_t *)dst, outer, rows, cols);
            else
                transpose_direct_u32((const uint32_t *)src, (uint32_t *)dst, outer, rows, cols);
            break;
        case 8:
            if (alias)
                transpose_tiled_u64((const uint64_t *)src, (uint64_t *)dst, outer, rows, cols);
            else
                transpose_direct_u64((const uint64_t *)src, (uint64_t *)dst, outer, rows, cols);
            break;
        default: {
            const unsigned char *s = (const unsigned char *)src;
            unsigned char       *d = (unsigned char *)dst;
            size_t               o, r, c;
            for (o = 0; o < outer; o++, s += rows * cols * elsize, d += rows * cols * elsize)
                for (r = 0; r < rows; r++)
                    for (c = 0; c < cols; c++)
                        memcpy(d + (c * rows + r) * elsize, s + (r * cols + c) * elsize, elsize);
        }
    }
}

/* Work out the slab shape for the axis parameter. Returns 1 if the chunk
 * needs reordering, 0 if not (axis off, or the reorder is a no-op), and -1
 * if the stored chunk shape is invalid. *nelmts gets the chunk's element
 * count either way. */
static int
pcodec_axis_shape(size_t cd_nelmts, const unsigned int cd_values[], size_t *nelmts, size_t *outer,
                  size_t *rows, size_t *cols)
{
    unsigned int ndims = cd_values[6];
    unsigned int axis  = cd_values[2];
    unsigned int i;
    size_t       n = 1, before = 1, after = 1;

    if (ndims == 0 || ndims > H5S_MAX_RANK || cd_nelmts < H5Z_PCODEC_NFIXED + (size_t)ndims || axis > ndims)
        return -1;
    for (i = 0; i < ndims; i++) {
        size_t dim = cd_values[H5Z_PCODEC_NFIXED + i];
        if (dim == 0 || n > SIZE_MAX / dim)
            return -1;
        n *= dim;
        if (axis > 0 && i < axis - 1)
            before *= dim;
        else if (axis > 0 && i > axis - 1)
            after *= dim;
    }
    *nelmts = n;
    if (axis == 0)
        return 0;
    *outer = before;
    *rows  = cd_values[H5Z_PCODEC_NFIXED + axis - 1];
    *cols  = after;
    return (*rows > 1 && *cols > 1) ? 1 : 0;
}

#ifndef FILTER_DECODE_ONLY
/* Upper bound on the compressed size of n elements split into pages of at most
 * max_page_n (0 = library default). Returns 0 if there is no valid bound.
 *
 * pco_standalone_guarantee_file_size assumes the default page size. Every page
 * is written with its own header, so smaller pages need more room. The bound
 * for a single element covers a file header, one page header and the footer,
 * so it is more than any one extra page can add. */
static size_t
pcodec_max_compressed_size(size_t n, unsigned char dtype, unsigned int max_page_n)
{
    size_t cap = pco_standalone_guarantee_file_size(n, dtype);
    size_t page_n, n_pages, per_page;

    if (cap == 0 || max_page_n == 0 || max_page_n >= H5Z_PCODEC_DEFAULT_PAGE)
        return cap;
    page_n   = max_page_n;
    n_pages  = n / page_n + (n % page_n != 0);
    per_page = pco_standalone_guarantee_file_size(1, dtype);
    if (per_page == 0 || n_pages > (SIZE_MAX - cap) / per_page)
        return 0;
    return cap + n_pages * per_page;
}
#endif

static size_t
H5Z_filter_pcodec(unsigned int flags, size_t cd_nelmts, const unsigned int cd_values[], size_t nbytes,
                  size_t *buf_size, void **buf)
{
    void         *outbuf = NULL;
    void         *tmp    = NULL;
    size_t        out_size;
    unsigned char dtype;
    size_t        elsize;
    int           swap, reorder;
    size_t        chunk_nelmts = 0, outer = 1, rows = 1, cols = 1;

    if (cd_nelmts < H5Z_PCODEC_NFIXED) {
        PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK,
                 "pcodec filter parameters are missing (set_local not run)");
        return 0;
    }
    if (cd_values[3] != H5Z_PCODEC_FORMAT_REV) {
        PUSH_ERR2("H5Z_filter_pcodec", H5E_CALLBACK, "unknown pcodec filter format revision %u",
                  cd_values[3]);
        return 0;
    }
    dtype = (unsigned char)cd_values[4];
    if (cd_values[4] > 255 || 0 == (elsize = pcodec_dtype_size(dtype))) {
        PUSH_ERR2("H5Z_filter_pcodec", H5E_CALLBACK, "unknown pcodec dtype code %u", cd_values[4]);
        return 0;
    }
    swap = (elsize > 1) && ((cd_values[5] != 0) != (host_is_big_endian() != 0));
    if ((reorder = pcodec_axis_shape(cd_nelmts, cd_values, &chunk_nelmts, &outer, &rows, &cols)) < 0 ||
        chunk_nelmts > SIZE_MAX / elsize) {
        PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "invalid pcodec chunk shape parameters");
        return 0;
    }

    if (flags & H5Z_FLAG_REVERSE) {
        /* Decompress */
        size_t        cap       = chunk_nelmts;
        size_t        n_written = 0;
        enum PcoError err;

        if (NULL == (outbuf = H5allocate_memory(cap * elsize, false))) {
            PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "can't allocate pcodec decompression buffer");
            return 0;
        }
        err = pco_standalone_simple_decompress_into(*buf, nbytes, dtype, outbuf, (size_t)cap, &n_written);
        if (err != PcoSuccess) {
            PUSH_ERR2("H5Z_filter_pcodec", H5E_CALLBACK, "pcodec decompression failed (%s)",
                      pcodec_error_name(err));
            goto error;
        }
        /* Without this check, HDF5 versions that accept a short buffer would
         * return its uninitialized tail as data */
        if (n_written != chunk_nelmts) {
            PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "pcodec chunk has the wrong number of elements");
            goto error;
        }
        if (swap)
            byteswap_inplace(outbuf, n_written, elsize);
        if (reorder) {
            void *restored;

            if (NULL == (restored = H5allocate_memory(cap * elsize, false))) {
                PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "can't allocate pcodec reorder buffer");
                goto error;
            }
            /* stored as (outer, cols, rows); restore (outer, rows, cols) */
            transpose_slabs(outbuf, restored, outer, cols, rows, elsize);
            H5free_memory(outbuf);
            outbuf = restored;
        }
        out_size = n_written * elsize;
    }
    else {
#ifdef FILTER_DECODE_ONLY
        PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "Filter present but encoding disabled");
        return 0;
#else
        /* Compress */
        size_t         n = nbytes / elsize;
        size_t         cap;
        PcoChunkConfig config;
        const void    *src = *buf;
        enum PcoError  err;

        if (nbytes % elsize != 0) {
            PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "chunk size is not a multiple of the element size");
            return 0;
        }
        /* A filter before this one that changes the data size (fletcher32, for
         * example) would give a chunk that can be written but never read */
        if (n != chunk_nelmts) {
            PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "chunk size does not match the pcodec chunk shape");
            return 0;
        }
        if (0 == (cap = pcodec_max_compressed_size(n, dtype, cd_values[1]))) {
            PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "pcodec can't bound the compressed size");
            return 0;
        }
        if (swap || reorder) {
            if (NULL == (tmp = malloc(nbytes))) {
                PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "can't allocate pcodec staging buffer");
                return 0;
            }
            if (reorder)
                transpose_slabs(*buf, tmp, outer, rows, cols, elsize);
            else
                memcpy(tmp, *buf, nbytes);
            if (swap)
                byteswap_inplace(tmp, n, elsize);
            src = tmp;
        }
        if (NULL == (outbuf = H5allocate_memory(cap, false))) {
            PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "can't allocate pcodec compression buffer");
            goto error;
        }
        memset(&config, 0, sizeof(config)); /* later pcodec versions may add fields */
        config.compression_level = cd_values[0];
        config.max_page_n        = cd_values[1];
        err = pco_standalone_simple_compress_into(src, n, dtype, &config, outbuf, cap, &out_size);
        if (err != PcoSuccess) {
            PUSH_ERR2("H5Z_filter_pcodec", H5E_CALLBACK, "pcodec compression failed (%s)",
                      pcodec_error_name(err));
            goto error;
        }
        free(tmp);
        tmp = NULL;
#endif
    }

    H5free_memory(*buf);
    *buf      = outbuf;
    *buf_size = out_size;
    return out_size;

error:
    free(tmp);
    if (outbuf)
        H5free_memory(outbuf);
    return 0;
}
