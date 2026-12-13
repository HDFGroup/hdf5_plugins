/*
 * Pcodec (pco) HDF5 filter
 *
 * Pcodec is a lossless codec for numerical sequences (integers and floats).
 * See https://github.com/pcodec/pcodec. This filter calls the C bindings
 * (the `cpcodec` crate, pco_c/ in the pcodec repository).
 *
 * Each compressed chunk is a pcodec "standalone" file, so a chunk read out
 * with H5Dread_chunk can be decompressed by any pcodec implementation.
 *
 * cd_values layout (8 values after set_local):
 *   [0] compression level, 0-12 (default 8).                 User-set, optional.
 *   [1] max elements per pcodec page, 0 = library default.   User-set, optional.
 *   [2] filter format revision (currently 1).                Set by set_local.
 *   [3] pcodec dtype code (PCO_TYPE_* in cpcodec.h).         Set by set_local.
 *   [4] element size in bytes.                               Set by set_local.
 *   [5] dataset byte order: 0 = little, 1 = big endian.      Set by set_local.
 *   [6] number of elements per chunk, low 32 bits.           Set by set_local.
 *   [7] number of elements per chunk, high 32 bits.          Set by set_local.
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "H5PLextern.h"

#include "cpcodec.h"

/* PROTOTYPE: this filter has no registered identifier yet. 400 is in the
 * 256-511 range that The HDF Group reserves for temporary testing. Replace
 * it with the identifier The HDF Group assigns before release. */
#ifndef H5Z_FILTER_PCODEC
#define H5Z_FILTER_PCODEC 400
#endif

#define H5Z_PCODEC_FORMAT_REV    1
#define H5Z_PCODEC_NPARAMS       8
#define H5Z_PCODEC_DEFAULT_LEVEL 8
#define H5Z_PCODEC_MAX_LEVEL     12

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
const H5Z_class3_t H5Z_PCODEC[1] = {{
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
const H5Z_class2_t H5Z_PCODEC[1] = {{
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

/* Map an HDF5 datatype to a pcodec dtype code; 0 if unsupported. */
static unsigned char
pcodec_dtype_from_h5(hid_t type_id, size_t *elsize)
{
    H5T_class_t cls  = H5Tget_class(type_id);
    size_t      size = H5Tget_size(type_id);

    *elsize = size;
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
        size_t spos, epos, esize, mpos, msize;

        if (H5Tget_fields(type_id, &spos, &epos, &esize, &mpos, &msize) < 0)
            return 0;
        /* Only IEEE 754 binary16/32/64 layouts */
        if (size == 2 && spos == 15 && epos == 10 && esize == 5 && mpos == 0 && msize == 10)
            return PCO_TYPE_F16;
        if (size == 4 && spos == 31 && epos == 23 && esize == 8 && mpos == 0 && msize == 23)
            return PCO_TYPE_F32;
        if (size == 8 && spos == 63 && epos == 52 && esize == 11 && mpos == 0 && msize == 52)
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
                 "pcodec filter supports only 8/16/32/64-bit integers and IEEE 16/32/64-bit floats");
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
    size_t        nelmts = H5Z_PCODEC_NPARAMS;
    unsigned int  values[H5Z_PCODEC_NPARAMS];
    unsigned int  out[H5Z_PCODEC_NPARAMS];
    hsize_t       chunk_dims[H5S_MAX_RANK];
    int           ndims, i;
    uint64_t      chunk_nelmts = 1;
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
    for (i = 0; i < ndims; i++)
        chunk_nelmts *= (uint64_t)chunk_dims[i];

    if (0 == (dtype = pcodec_dtype_from_h5(type_id, &elsize))) {
        PUSH_ERR("H5Z_pcodec_set_local", H5E_BADTYPE, "unsupported datatype for pcodec filter");
        return -1;
    }

    out[0] = (nelmts > 0) ? values[0] : H5Z_PCODEC_DEFAULT_LEVEL;
    if (out[0] > H5Z_PCODEC_MAX_LEVEL)
        out[0] = H5Z_PCODEC_MAX_LEVEL;
    out[1] = (nelmts > 1) ? values[1] : 0;
    out[2] = H5Z_PCODEC_FORMAT_REV;
    out[3] = dtype;
    out[4] = (unsigned int)elsize;
    out[5] = (elsize > 1 && H5Tget_order(type_id) == H5T_ORDER_BE) ? 1 : 0;
    out[6] = (unsigned int)(chunk_nelmts & 0xFFFFFFFFu);
    out[7] = (unsigned int)(chunk_nelmts >> 32);

    if (H5Pmodify_filter(dcpl_id, H5Z_FILTER_PCODEC, flags, H5Z_PCODEC_NPARAMS, out) < 0) {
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

static size_t
H5Z_filter_pcodec(unsigned int flags, size_t cd_nelmts, const unsigned int cd_values[], size_t nbytes,
                  size_t *buf_size, void **buf)
{
    void         *outbuf = NULL;
    void         *tmp    = NULL;
    size_t        out_size;
    unsigned char dtype;
    size_t        elsize;
    int           swap;

    if (cd_nelmts < H5Z_PCODEC_NPARAMS) {
        PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK,
                 "pcodec filter parameters are missing (set_local not run)");
        return 0;
    }
    if (cd_values[2] != H5Z_PCODEC_FORMAT_REV) {
        PUSH_ERR2("H5Z_filter_pcodec", H5E_CALLBACK, "unknown pcodec filter format revision %u",
                  cd_values[2]);
        return 0;
    }
    dtype  = (unsigned char)cd_values[3];
    elsize = cd_values[4];
    swap   = (elsize > 1) && ((cd_values[5] != 0) != (host_is_big_endian() != 0));
    if (elsize == 0) {
        PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "invalid element size");
        return 0;
    }

    if (flags & H5Z_FLAG_REVERSE) {
        /* Decompress */
        uint64_t      cap       = (uint64_t)cd_values[6] | ((uint64_t)cd_values[7] << 32);
        size_t        n_written = 0;
        enum PcoError err;

        if (cap == 0 || cap > SIZE_MAX / elsize) {
            PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "invalid chunk size");
            return 0;
        }
        if (NULL == (outbuf = H5allocate_memory((size_t)cap * elsize, false))) {
            PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "can't allocate pcodec decompression buffer");
            return 0;
        }
        err = pco_standalone_simple_decompress_into(*buf, nbytes, dtype, outbuf, (size_t)cap, &n_written);
        if (err != PcoSuccess) {
            PUSH_ERR2("H5Z_filter_pcodec", H5E_CALLBACK, "pcodec decompression failed (error %d)", (int)err);
            goto error;
        }
        if (swap)
            byteswap_inplace(outbuf, n_written, elsize);
        out_size = n_written * elsize;
    }
    else {
#ifdef FILTER_DECODE_ONLY
        PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "Filter present but encoding disabled");
        return 0;
#else
        /* Compress */
        size_t         n   = nbytes / elsize;
        size_t         cap = pco_standalone_guarantee_file_size(n, dtype);
        PcoChunkConfig config;
        const void    *src = *buf;
        enum PcoError  err;

        if (nbytes % elsize != 0) {
            PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "chunk size is not a multiple of the element size");
            return 0;
        }
        if (cap == 0) {
            PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "pcodec can't bound the compressed size");
            return 0;
        }
        if (swap) {
            if (NULL == (tmp = malloc(nbytes))) {
                PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "can't allocate byte-swap buffer");
                return 0;
            }
            memcpy(tmp, *buf, nbytes);
            byteswap_inplace(tmp, n, elsize);
            src = tmp;
        }
        if (NULL == (outbuf = H5allocate_memory(cap, false))) {
            PUSH_ERR("H5Z_filter_pcodec", H5E_CALLBACK, "can't allocate pcodec compression buffer");
            goto error;
        }
        config.compression_level = cd_values[0];
        config.max_page_n        = cd_values[1];
        err = pco_standalone_simple_compress_into(src, n, dtype, &config, outbuf, cap, &out_size);
        if (err != PcoSuccess) {
            PUSH_ERR2("H5Z_filter_pcodec", H5E_CALLBACK, "pcodec compression failed (error %d)", (int)err);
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
