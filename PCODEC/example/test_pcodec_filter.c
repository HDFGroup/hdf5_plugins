/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * Copyright by The HDF Group.                                               *
 * All rights reserved.                                                      *
 *                                                                           *
 * This file is part of the HDF5 pcodec filter plugin source.  The full      *
 * copyright notice, including terms governing use, modification, and        *
 * redistribution, is contained in the file COPYING, which can be found at   *
 * the root of the source code distribution tree.  If you do not have access *
 * to this file, you may request a copy from help@hdfgroup.org.              *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

/************************************************************

  Tests for the pcodec filter that go beyond the example program:
  every supported datatype in both byte orders, nonstandard datatypes,
  every axis of a 3-D chunk, small pages, invalid parameters, and
  chunks whose element count does not match the dataset. Files are
  kept in memory.

 ************************************************************/

#include "hdf5.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Identifier registered with The HDF Group */
#define H5Z_FILTER_PCODEC 32036

#define NELMTS_MAX 4096

static int nfailed = 0;

#define CHECK(cond, ...)                                                                                     \
    do {                                                                                                     \
        if (!(cond)) {                                                                                       \
            printf("FAILED (line %d): ", __LINE__);                                                          \
            printf(__VA_ARGS__);                                                                             \
            printf("\n");                                                                                    \
            nfailed++;                                                                                       \
        }                                                                                                    \
    } while (0)

/* Calls that only prepare a test; the program can't go on if one fails */
#define SETUP(cond)                                                                                          \
    do {                                                                                                     \
        if (!(cond)) {                                                                                       \
            printf("FAILED (line %d): test setup: %s\n", __LINE__, #cond);                                   \
            H5Eprint2(H5E_DEFAULT, stdout);                                                                  \
            exit(EXIT_FAILURE);                                                                              \
        }                                                                                                    \
    } while (0)

/* Deterministic pseudo-random bytes (xorshift), which pcodec can't compress */
static void
fill_noise(unsigned char *buf, size_t nbytes)
{
    static uint64_t x = 88172645463325252ULL;
    size_t          i;

    for (i = 0; i < nbytes; i++) {
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        buf[i] = (unsigned char)(x >> 32);
    }
}

struct find_text {
    const char *text;
    int         found;
};

static herr_t
find_text_cb(unsigned n, const H5E_error2_t *err, void *data)
{
    struct find_text *f = (struct find_text *)data;

    (void)n;
    if (err->desc && strstr(err->desc, f->text))
        f->found = 1;
    return 0;
}

/* Whether the current error stack has a message containing text. This shows
 * that the filter itself rejected the input, not a later step in HDF5. */
static int
error_mentions(const char *text)
{
    struct find_text f;

    f.text  = text;
    f.found = 0;
    H5Ewalk2(H5E_DEFAULT, H5E_WALK_UPWARD, find_text_cb, &f);
    return f.found;
}

/* Same for messages from the filter callback. HDF5 releases up to at least
 * 2.0.0 drop those and report only that the filter failed. */
static int
filter_error_mentions(const char *text)
{
    return error_mentions(text) || error_mentions("filter returned failure");
}

static hid_t
create_dataset(hid_t file_id, const char *name, hid_t type_id, int rank, const hsize_t *dims,
               const hsize_t *chunk, int fletcher_first, size_t cd_nelmts, const unsigned int *cd_values)
{
    hid_t space_id, dcpl_id, dset_id;

    SETUP((space_id = H5Screate_simple(rank, dims, NULL)) >= 0);
    SETUP((dcpl_id = H5Pcreate(H5P_DATASET_CREATE)) >= 0);
    SETUP(H5Pset_chunk(dcpl_id, rank, chunk) >= 0);
    if (fletcher_first)
        SETUP(H5Pset_fletcher32(dcpl_id) >= 0);
    SETUP(H5Pset_filter(dcpl_id, H5Z_FILTER_PCODEC, H5Z_FLAG_MANDATORY, cd_nelmts, cd_values) >= 0);
    dset_id = H5Dcreate2(file_id, name, type_id, space_id, H5P_DEFAULT, dcpl_id, H5P_DEFAULT);
    if (dset_id >= 0) {
        H5Pclose(dcpl_id);
        H5Sclose(space_id);
    }
    else {
        /* Close without clearing the error stack, which the caller checks */
        hid_t estack_id = H5Eget_current_stack();
        H5Pclose(dcpl_id);
        H5Sclose(space_id);
        H5Eset_current_stack(estack_id);
    }
    return dset_id;
}

/* Write data, drop it from the chunk cache, read it back and compare. The
 * memory type is the file type, so values are compared bit for bit. */
static void
round_trip(hid_t file_id, const char *label, hid_t type_id, int rank, const hsize_t *dims,
           const hsize_t *chunk, size_t cd_nelmts, const unsigned int *cd_values, const void *data)
{
    static unsigned char out[NELMTS_MAX * 8];
    size_t               nbytes = H5Tget_size(type_id);
    hid_t                dset_id;
    int                  i;

    for (i = 0; i < rank; i++)
        nbytes *= (size_t)dims[i];
    SETUP(nbytes <= sizeof(out));

    dset_id = create_dataset(file_id, label, type_id, rank, dims, chunk, 0, cd_nelmts, cd_values);
    CHECK(dset_id >= 0, "%s: create", label);
    if (dset_id < 0)
        return;
    CHECK(H5Dwrite(dset_id, type_id, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) >= 0, "%s: write", label);
    /* Chunks are compressed when they are flushed, so errors show up here */
    CHECK(H5Dclose(dset_id) >= 0, "%s: close after writing", label);

    SETUP((dset_id = H5Dopen2(file_id, label, H5P_DEFAULT)) >= 0);
    memset(out, 0xA5, sizeof(out));
    CHECK(H5Dread(dset_id, type_id, H5S_ALL, H5S_ALL, H5P_DEFAULT, out) >= 0, "%s: read", label);
    CHECK(memcmp(out, data, nbytes) == 0, "%s: values differ after the round trip", label);
    H5Dclose(dset_id);
}

/* A half-precision type built by hand: H5T_IEEE_F16LE needs HDF5 1.14.4 */
static hid_t
make_float16(H5T_order_t order)
{
    hid_t type_id;

    SETUP((type_id = H5Tcopy(H5T_IEEE_F32LE)) >= 0);
    SETUP(H5Tset_fields(type_id, 15, 10, 5, 0, 10) >= 0);
    SETUP(H5Tset_size(type_id, 2) >= 0);
    SETUP(H5Tset_ebias(type_id, 15) >= 0);
    SETUP(H5Tset_order(type_id, order) >= 0);
    return type_id;
}

static void
test_types(hid_t file_id)
{
    const hsize_t        dims[3] = {8, 10, 12}, chunk[3] = {4, 5, 6};
    static unsigned char noise[8 * 10 * 12 * 8];
    hid_t                f16le = make_float16(H5T_ORDER_LE), f16be = make_float16(H5T_ORDER_BE);
    struct {
        const char *name;
        hid_t       type_id;
    } types[20];
    char         label[64];
    unsigned int cd[3]  = {8, 0, 0};
    size_t       ntypes = 0, i;

#define ADD_TYPE(n, t)                                                                                       \
    do {                                                                                                     \
        types[ntypes].name      = n;                                                                         \
        types[ntypes++].type_id = t;                                                                         \
    } while (0)
    ADD_TYPE("i8", H5T_STD_I8LE);
    ADD_TYPE("u8", H5T_STD_U8LE);
    ADD_TYPE("i16le", H5T_STD_I16LE);
    ADD_TYPE("i16be", H5T_STD_I16BE);
    ADD_TYPE("u16le", H5T_STD_U16LE);
    ADD_TYPE("u16be", H5T_STD_U16BE);
    ADD_TYPE("i32le", H5T_STD_I32LE);
    ADD_TYPE("i32be", H5T_STD_I32BE);
    ADD_TYPE("u32le", H5T_STD_U32LE);
    ADD_TYPE("u32be", H5T_STD_U32BE);
    ADD_TYPE("i64le", H5T_STD_I64LE);
    ADD_TYPE("i64be", H5T_STD_I64BE);
    ADD_TYPE("u64le", H5T_STD_U64LE);
    ADD_TYPE("u64be", H5T_STD_U64BE);
    ADD_TYPE("f16le", f16le);
    ADD_TYPE("f16be", f16be);
    ADD_TYPE("f32le", H5T_IEEE_F32LE);
    ADD_TYPE("f32be", H5T_IEEE_F32BE);
    ADD_TYPE("f64le", H5T_IEEE_F64LE);
    ADD_TYPE("f64be", H5T_IEEE_F64BE);
#undef ADD_TYPE

    fill_noise(noise, sizeof(noise));
    /* Axis 2 of a 3-D chunk is the case with more than one slab to reorder */
    for (i = 0; i < ntypes; i++)
        for (cd[2] = 0; cd[2] <= 3; cd[2]++) {
            snprintf(label, sizeof(label), "type_%s_axis%u", types[i].name, cd[2]);
            round_trip(file_id, label, types[i].type_id, 3, dims, chunk, 3, cd, noise);
        }
    H5Tclose(f16le);
    H5Tclose(f16be);
}

/* Types that have a supported size but not the plain layout pcodec works on */
static void
test_nonstandard_types(hid_t file_id)
{
    const hsize_t      dims[1] = {200};
    const unsigned int cd[1]   = {8};
    struct {
        const char *name;
        hid_t       type_id;
    } types[6];
    int i;

    /* 12 significant bits in 16, at the bottom and at the top */
    types[0].name = "int_12_bit";
    SETUP((types[0].type_id = H5Tcopy(H5T_STD_I16LE)) >= 0);
    SETUP(H5Tset_precision(types[0].type_id, 12) >= 0);
    types[1].name = "int_12_bit_offset_4";
    SETUP((types[1].type_id = H5Tcopy(H5T_STD_U16BE)) >= 0);
    SETUP(H5Tset_precision(types[1].type_id, 12) >= 0);
    SETUP(H5Tset_offset(types[1].type_id, 4) >= 0);
    types[2].name = "int_24_bit";
    SETUP((types[2].type_id = H5Tcopy(H5T_STD_I32LE)) >= 0);
    SETUP(H5Tset_precision(types[2].type_id, 24) >= 0);
    /* IEEE field positions, but a different meaning of the bits */
    types[3].name = "float32_ebias";
    SETUP((types[3].type_id = H5Tcopy(H5T_IEEE_F32LE)) >= 0);
    SETUP(H5Tset_ebias(types[3].type_id, 126) >= 0);
    types[4].name = "float64_norm_none";
    SETUP((types[4].type_id = H5Tcopy(H5T_IEEE_F64LE)) >= 0);
    SETUP(H5Tset_norm(types[4].type_id, H5T_NORM_NONE) >= 0);
    types[5].name    = "float16_ebias";
    types[5].type_id = make_float16(H5T_ORDER_LE);
    SETUP(H5Tset_ebias(types[5].type_id, 16) >= 0);

    for (i = 0; i < 6; i++) {
        hid_t dset_id = create_dataset(file_id, types[i].name, types[i].type_id, 1, dims, dims, 0, 1, cd);
        CHECK(dset_id < 0, "%s: a nonstandard datatype was accepted", types[i].name);
        CHECK(error_mentions("pcodec filter supports only"), "%s: wrong error message", types[i].name);
        if (dset_id >= 0)
            H5Dclose(dset_id);
        H5Tclose(types[i].type_id);
    }
}

/* Small pages add a header each. On data that doesn't compress, the output is
 * then much larger than the bound for the default page size. */
static void
test_page_size(hid_t file_id)
{
    const hsize_t        dims[1]  = {NELMTS_MAX};
    const unsigned int   pages[5] = {1, 7, 256, NELMTS_MAX, 16777216};
    static unsigned char noise[NELMTS_MAX * 8];
    unsigned int         cd[2] = {8, 0};
    char                 label[64];
    int                  i;

    fill_noise(noise, sizeof(noise));
    for (i = 0; i < 5; i++) {
        cd[1] = pages[i];
        snprintf(label, sizeof(label), "page_%u_i16", pages[i]);
        round_trip(file_id, label, H5T_STD_I16LE, 1, dims, dims, 2, cd, noise);
        snprintf(label, sizeof(label), "page_%u_f64", pages[i]);
        round_trip(file_id, label, H5T_IEEE_F64LE, 1, dims, dims, 2, cd, noise);
    }
}

static void
test_invalid_parameters(hid_t file_id)
{
    const hsize_t      dims[2]     = {20, 10};
    const unsigned int bad_axis[3] = {8, 0, 3}, bad_page[2] = {8, 16777217}, high_level[1] = {13};
    unsigned int       flags, stored[16];
    size_t             nstored = 16;
    hid_t              dset_id, dcpl_id;

    dset_id = create_dataset(file_id, "bad_axis", H5T_STD_I32LE, 2, dims, dims, 0, 3, bad_axis);
    CHECK(dset_id < 0, "an axis above the chunk rank was accepted");
    CHECK(error_mentions("axis parameter is larger"), "bad axis: wrong error message");

    dset_id = create_dataset(file_id, "bad_page", H5T_STD_I32LE, 2, dims, dims, 0, 2, bad_page);
    CHECK(dset_id < 0, "a page size above 2^24 was accepted");
    CHECK(error_mentions("page size is larger"), "bad page size: wrong error message");

    /* Levels above 12 are lowered to 12 */
    dset_id = create_dataset(file_id, "high_level", H5T_STD_I32LE, 2, dims, dims, 0, 1, high_level);
    CHECK(dset_id >= 0, "compression level 13 was not lowered to 12");
    if (dset_id >= 0) {
        SETUP((dcpl_id = H5Dget_create_plist(dset_id)) >= 0);
        SETUP(H5Pget_filter_by_id2(dcpl_id, H5Z_FILTER_PCODEC, &flags, &nstored, stored, 0, NULL, NULL) >= 0);
        CHECK(stored[0] == 12, "stored compression level is %u, not 12", stored[0]);
        H5Pclose(dcpl_id);
        H5Dclose(dset_id);
    }
}

/* HDF5 2.x allows chunk dimensions of 2^32 and more in the 2.0 file format.
 * They don't fit in cd_values, so the filter has to refuse them. */
static void
test_huge_chunk_dimension(void)
{
#if H5_VERSION_GE(2, 0, 0)
    const hsize_t      dims[1] = {((hsize_t)1 << 32) + 1};
    const unsigned int cd[1]   = {8};
    hid_t              fapl_id, file_id, dset_id;

    SETUP((fapl_id = H5Pcreate(H5P_FILE_ACCESS)) >= 0);
    SETUP(H5Pset_fapl_core(fapl_id, 65536, 0) >= 0);
    SETUP(H5Pset_libver_bounds(fapl_id, H5F_LIBVER_LATEST, H5F_LIBVER_LATEST) >= 0);
    SETUP((file_id = H5Fcreate("test_pcodec_huge.h5", H5F_ACC_TRUNC, H5P_DEFAULT, fapl_id)) >= 0);
    dset_id = create_dataset(file_id, "huge", H5T_STD_I8LE, 1, dims, dims, 0, 1, cd);
    CHECK(dset_id < 0, "a chunk dimension above 2^32 was accepted");
    CHECK(error_mentions("chunk dimensions smaller than 2^32"), "huge chunk: wrong error message");
    H5Fclose(file_id);
    H5Pclose(fapl_id);
#else
    printf("Huge chunk dimensions: skipped, needs HDF5 2.0 or later\n");
#endif
}

/* A valid pcodec chunk with fewer elements than the dataset's chunks has to be
 * an error. Otherwise the reader gets uninitialized memory as data. */
static void
test_short_chunk(hid_t file_id)
{
    const hsize_t        small[1] = {100}, large[1] = {200}, origin[1] = {0};
    const unsigned int   cd[1] = {8};
    static int32_t       data[200], out[200];
    static unsigned char raw[4096];
    uint32_t             mask = 0;
    hsize_t              raw_size;
    hid_t                dset_id;
    herr_t               status;
    int                  i;

    for (i = 0; i < 200; i++)
        data[i] = 1000 + 3 * i;

    SETUP((dset_id = create_dataset(file_id, "small", H5T_STD_I32LE, 1, small, small, 0, 1, cd)) >= 0);
    SETUP(H5Dwrite(dset_id, H5T_NATIVE_INT32, H5S_ALL, H5S_ALL, H5P_DEFAULT, data) >= 0);
    SETUP(H5Dflush(dset_id) >= 0);
    SETUP(H5Dget_chunk_storage_size(dset_id, origin, &raw_size) >= 0);
    SETUP(raw_size <= sizeof(raw));
#if H5_VERSION_GE(2, 0, 0)
    {
        size_t buf_size = sizeof(raw);
        SETUP(H5Dread_chunk2(dset_id, H5P_DEFAULT, origin, &mask, raw, &buf_size) >= 0);
    }
#else
    SETUP(H5Dread_chunk(dset_id, H5P_DEFAULT, origin, &mask, raw) >= 0);
#endif
    H5Dclose(dset_id);

    SETUP((dset_id = create_dataset(file_id, "large", H5T_STD_I32LE, 1, large, large, 0, 1, cd)) >= 0);
    SETUP(H5Dwrite_chunk(dset_id, H5P_DEFAULT, 0, origin, (size_t)raw_size, raw) >= 0);
    status = H5Dread(dset_id, H5T_NATIVE_INT32, H5S_ALL, H5S_ALL, H5P_DEFAULT, out);
    CHECK(status < 0, "a chunk with too few elements was read without an error");
    CHECK(filter_error_mentions("wrong number of elements"), "short chunk: wrong error message");
    H5Dclose(dset_id);
}

/* fletcher32 before pcodec appends a checksum, so pcodec sees one element more
 * than the chunk holds. This has to fail when writing, not when reading. */
static void
test_size_changing_filter(hid_t file_id)
{
    const hsize_t      dims[1] = {200};
    const unsigned int cd[1]   = {8};
    static int32_t     data[200];
    hid_t              dset_id;
    herr_t             status;

    SETUP((dset_id = create_dataset(file_id, "fletcher", H5T_STD_I32LE, 1, dims, dims, 1, 1, cd)) >= 0);
    status = H5Dwrite(dset_id, H5T_NATIVE_INT32, H5S_ALL, H5S_ALL, H5P_DEFAULT, data);
    if (status >= 0)
        status = H5Dflush(dset_id);
    CHECK(status < 0, "a chunk with a checksum in front of pcodec was written without an error");
    CHECK(filter_error_mentions("does not match the pcodec chunk shape"), "fletcher32: wrong error message");
    H5Dclose(dset_id);
}

/* Exercise the padded stack-tile transpose path (destination row stride a
 * multiple of 2 KiB, cols >= 8) across all element sizes, both full 16x16
 * tiles and partial tails, and multiple outer slabs. The write reaches it in
 * all cases but alias_f64_read, where the inverse transpose of the read does. */
static void
test_aliasing_transpose(hid_t file_id)
{
    static unsigned char noise[NELMTS_MAX * 8];
    const hsize_t        d8[2]  = {2048, 10};
    const hsize_t        d16[2] = {1024, 10};
    const hsize_t        d32[2] = {512, 10};
    const hsize_t        d64[2] = {256, 16};
    const hsize_t        drd[2] = {10, 256};
    const hsize_t        d3d[3] = {2, 256, 8};
    const unsigned int   cd1[3] = {8, 0, 1};
    const unsigned int   cd2[3] = {8, 0, 2};

    fill_noise(noise, sizeof(noise));
    round_trip(file_id, "alias_u8", H5T_STD_U8LE, 2, d8, d8, 3, cd1, noise);
    round_trip(file_id, "alias_u16", H5T_STD_U16LE, 2, d16, d16, 3, cd1, noise);
    round_trip(file_id, "alias_f32", H5T_IEEE_F32LE, 2, d32, d32, 3, cd1, noise);
    round_trip(file_id, "alias_f64", H5T_IEEE_F64LE, 2, d64, d64, 3, cd1, noise);
    round_trip(file_id, "alias_f64_read", H5T_IEEE_F64LE, 2, drd, drd, 3, cd1, noise);
    round_trip(file_id, "alias_f64_3d", H5T_IEEE_F64LE, 3, d3d, d3d, 3, cd2, noise);
}

int
main(void)
{
    hid_t fapl_id, file_id;

    /* Errors are expected in some tests; failed checks print their own message */
    H5Eset_auto2(H5E_DEFAULT, NULL, NULL);

    if (H5Zfilter_avail(H5Z_FILTER_PCODEC) <= 0) {
        printf("FAILED: pcodec filter not found, check HDF5_PLUGIN_PATH\n");
        return EXIT_FAILURE;
    }
    SETUP((fapl_id = H5Pcreate(H5P_FILE_ACCESS)) >= 0);
    SETUP(H5Pset_fapl_core(fapl_id, 1 << 20, 0) >= 0);
    SETUP((file_id = H5Fcreate("test_pcodec_filter.h5", H5F_ACC_TRUNC, H5P_DEFAULT, fapl_id)) >= 0);

    test_types(file_id);
    test_nonstandard_types(file_id);
    test_page_size(file_id);
    test_invalid_parameters(file_id);
    test_huge_chunk_dimension();
    test_short_chunk(file_id);
    test_size_changing_filter(file_id);
    test_aliasing_transpose(file_id);

    H5Fclose(file_id);
    H5Pclose(fapl_id);

    if (nfailed) {
        printf("%d checks failed\n", nfailed);
        return EXIT_FAILURE;
    }
    printf("All pcodec filter tests passed\n");
    return EXIT_SUCCESS;
}
