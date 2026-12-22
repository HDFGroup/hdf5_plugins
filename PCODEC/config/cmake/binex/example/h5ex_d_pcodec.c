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

  This example shows how to write data to and read it from datasets
  using pcodec compression. It writes a little-endian 32-bit integer
  dataset, a big-endian 64-bit float dataset, and a (time, channel)
  16-bit integer dataset compressed along its time axis (cd_values[2]),
  reads them back and checks that they are unchanged.

  The pcodec filter is not part of HDF5; the library discovers,
  loads and registers it at run time from HDF5_PLUGIN_PATH.

 ************************************************************/

#include "hdf5.h"
#include <stdio.h>
#include <stdlib.h>

#define FILENAME "h5ex_d_pcodec.h5"
#define DATASET1 "DS1"
#define DATASET2 "DS2"
#define DATASET3 "DS3"
#define NTIME    100
#define NCHAN    4
#define DIM0     2
#define DIM1     200
#define CHUNK0   1
#define CHUNK1   DIM1

/* PROTOTYPE: temporary identifier from the testing range, see H5Zpcodec.c */
#define H5Z_FILTER_PCODEC 400

static int
write_dataset(hid_t file_id, const char *name, hid_t file_type, hid_t mem_type, const hsize_t dims[2],
              const hsize_t chunk[2], size_t cd_nelmts, const unsigned int cd_values[], const void *wdata)
{
    hid_t space_id  = H5I_INVALID_HID;
    hid_t dcpl_id   = H5I_INVALID_HID;
    hid_t dset_id   = H5I_INVALID_HID;
    int   ret_value = -1;

    if ((space_id = H5Screate_simple(2, dims, NULL)) < 0)
        goto done;
    if ((dcpl_id = H5Pcreate(H5P_DATASET_CREATE)) < 0)
        goto done;
    if (H5Pset_filter(dcpl_id, H5Z_FILTER_PCODEC, H5Z_FLAG_MANDATORY, cd_nelmts, cd_values) < 0)
        goto done;
    if (H5Pset_chunk(dcpl_id, 2, chunk) < 0)
        goto done;
    if ((dset_id = H5Dcreate(file_id, name, file_type, space_id, H5P_DEFAULT, dcpl_id, H5P_DEFAULT)) < 0) {
        printf("failed to create dataset %s.\n", name);
        goto done;
    }
    if (H5Dwrite(dset_id, mem_type, H5S_ALL, H5S_ALL, H5P_DEFAULT, wdata) < 0) {
        printf("failed to write dataset %s.\n", name);
        goto done;
    }
    /* Chunks may be compressed only when the dataset is closed, so a
     * compression error can show up here */
    if (H5Dclose(dset_id) < 0) {
        dset_id = H5I_INVALID_HID;
        printf("failed to close dataset %s.\n", name);
        goto done;
    }
    dset_id   = H5I_INVALID_HID;
    ret_value = 0;

done:
    if (dset_id >= 0)
        H5Dclose(dset_id);
    if (dcpl_id >= 0)
        H5Pclose(dcpl_id);
    if (space_id >= 0)
        H5Sclose(space_id);
    return ret_value;
}

int
main(void)
{
    hid_t        file_id = H5I_INVALID_HID;
    hid_t        dset_id = H5I_INVALID_HID;
    hid_t        dcpl_id = H5I_INVALID_HID;
    htri_t       avail;
    H5Z_filter_t filter_id;
    char         filter_name[128];
    size_t       nelmts = 16;
    unsigned int flags, filter_config;
    unsigned int values_out[16];
    int          wint[DIM0][DIM1], rint[DIM0][DIM1];
    double       wdbl[DIM0][DIM1], rdbl[DIM0][DIM1];
    short        wsht[NTIME][NCHAN], rsht[NTIME][NCHAN];
    hsize_t      dims[2] = {DIM0, DIM1}, chunk[2] = {CHUNK0, CHUNK1};
    hsize_t      ts_dims[2] = {NTIME, NCHAN}, ts_chunk[2] = {NTIME / 2, NCHAN};
    /* level 8; level 8, default page size, compress along dimension 0 (time) */
    const unsigned int cd_flat[1] = {8}, cd_time[3] = {8, 0, 1};
    int                i, j, num_diff = 0;
    int                ret_value = 1;

    /* Smooth integer and float series, the kind of data pcodec compresses well */
    for (i = 0; i < DIM0; i++)
        for (j = 0; j < DIM1; j++) {
            wint[i][j] = 1000000 + 37 * j + (j * j) / 50 - 5000 * i;
            wdbl[i][j] = 20.5 + 0.125 * j - 3.0 * i;
        }
    for (i = 0; i < NTIME; i++)
        for (j = 0; j < NCHAN; j++)
            wsht[i][j] = (short)(100 * j + 3 * i - (i * i) / 40);

    avail = H5Zfilter_avail(H5Z_FILTER_PCODEC);
    if (avail > 0) {
        H5Zget_filter_info(H5Z_FILTER_PCODEC, &filter_config);
        if ((filter_config & H5Z_FILTER_CONFIG_ENCODE_ENABLED) &&
            (filter_config & H5Z_FILTER_CONFIG_DECODE_ENABLED))
            printf("pcodec filter is available for encoding and decoding.\n");
    }
    else {
        printf("H5Zfilter_avail - not found.\n");
        goto done;
    }

    if ((file_id = H5Fcreate(FILENAME, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT)) < 0)
        goto done;
    printf("....Writing pcodec compressed int32 (little endian) data ................\n");
    if (write_dataset(file_id, DATASET1, H5T_STD_I32LE, H5T_NATIVE_INT, dims, chunk, 1, cd_flat, wint) < 0)
        goto done;
    printf("....Writing pcodec compressed float64 (big endian) data ................\n");
    if (write_dataset(file_id, DATASET2, H5T_IEEE_F64BE, H5T_NATIVE_DOUBLE, dims, chunk, 1, cd_flat, wdbl) <
        0)
        goto done;
    printf("....Writing pcodec compressed (time, channel) int16 data along time ....\n");
    if (write_dataset(file_id, DATASET3, H5T_STD_I16LE, H5T_NATIVE_SHORT, ts_dims, ts_chunk, 3, cd_time,
                      wsht) < 0)
        goto done;
    if (H5Fclose(file_id) < 0) {
        file_id = H5I_INVALID_HID;
        printf("failed to close %s.\n", FILENAME);
        goto done;
    }
    file_id = H5I_INVALID_HID;
    if (H5close() < 0) {
        printf("\nFAILED to close library\n");
        goto done;
    }

    printf("....Close the file and reopen for reading ........\n");
    if ((file_id = H5Fopen(FILENAME, H5F_ACC_RDONLY, H5P_DEFAULT)) < 0)
        goto done;
    if ((dset_id = H5Dopen(file_id, DATASET1, H5P_DEFAULT)) < 0)
        goto done;
    if ((dcpl_id = H5Dget_create_plist(dset_id)) < 0)
        goto done;
    filter_id =
        H5Pget_filter2(dcpl_id, 0, &flags, &nelmts, values_out, sizeof(filter_name), filter_name, NULL);
    printf("Filter info is available from the dataset creation property\n");
    if (filter_id == H5Z_FILTER_PCODEC) {
        printf("   Filter identifier is %d\n", filter_id);
        printf("   Number of parameters is %zu, compression level %u, axis %u, pcodec dtype %u\n", nelmts,
               values_out[0], values_out[2], values_out[4]);
        printf("   To find more about the filter check %s\n", filter_name);
    }
    else
        printf("   Not expected filter\n");

    printf("....Reading pcodec compressed data ................\n");
    if (H5Dread(dset_id, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, rint) < 0) {
        printf("failed to read %s.\n", DATASET1);
        goto done;
    }
    H5Dclose(dset_id);
    if ((dset_id = H5Dopen(file_id, DATASET2, H5P_DEFAULT)) < 0)
        goto done;
    if (H5Dread(dset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT, rdbl) < 0) {
        printf("failed to read %s.\n", DATASET2);
        goto done;
    }
    H5Dclose(dset_id);
    if ((dset_id = H5Dopen(file_id, DATASET3, H5P_DEFAULT)) < 0)
        goto done;
    if (H5Dread(dset_id, H5T_NATIVE_SHORT, H5S_ALL, H5S_ALL, H5P_DEFAULT, rsht) < 0) {
        printf("failed to read %s.\n", DATASET3);
        goto done;
    }

    for (i = 0; i < DIM0; i++)
        for (j = 0; j < DIM1; j++) {
            if (rint[i][j] != wint[i][j])
                num_diff++;
            if (rdbl[i][j] != wdbl[i][j])
                num_diff++;
        }
    for (i = 0; i < NTIME; i++)
        for (j = 0; j < NCHAN; j++)
            if (rsht[i][j] != wsht[i][j])
                num_diff++;
    printf("PCODEC number of differing array elements=%d\n", num_diff);

    if (H5Zfilter_avail(H5Z_FILTER_PCODEC) > 0)
        printf("pcodec filter is available now since H5Dread triggered loading of the filter.\n");

    ret_value = (num_diff == 0) ? 0 : 1;

done:
    if (dcpl_id >= 0)
        H5Pclose(dcpl_id);
    if (dset_id >= 0)
        H5Dclose(dset_id);
    if (file_id >= 0)
        H5Fclose(file_id);
    return ret_value;
}
