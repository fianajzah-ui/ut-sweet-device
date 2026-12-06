/* MAP-15 — Native Logical Partition Mapping Validation. READ-ONLY. NO HALIUM.
 * MAP-06B ground truth → MAP-08 parser → MAP-13 pipeline → MAP-14 executor input.
 * Independent checked-arithmetic validation; does NOT recompute/replace parser output; no DM; no change earlier components. */
#ifndef NATIVE_LP_VALIDATION_H
#define NATIVE_LP_VALIDATION_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LPV_SECTOR_BYTES 512u
#define LPV_SOURCE_NAME "super"
#define LPV_GROUP_NAME "qti_dynamic_partitions"
#define LPV_NAME_MAX 128u

/* MAP-06B source device */
#define LPV_SUPER_SIZE_BYTES 9126805504ULL
#define LPV_SUPER_SECTORS (LPV_SUPER_SIZE_BYTES/LPV_SECTOR_BYTES) /* 17825792 */
#define LPV_FIRST_LOGICAL_SECTOR 2048u
#define LPV_ALIGNMENT_BYTES 1048576u
#define LPV_ALIGNMENT_OFFSET 0u
#define LPV_LOGICAL_BLOCK_SIZE 4096u
#define LPV_METADATA_SLOT_COUNT 2u
#define LPV_LP_VERSION_MAJOR 10u
#define LPV_NUM_PARTITIONS 6u

/* MAP-06B ground truth (not recomputed) */
typedef struct { const char *name; uint64_t start; uint64_t length; uint64_t bytes; } lpv_truth_t;
extern const lpv_truth_t LPV_TRUTH[LPV_NUM_PARTITIONS];

/* mapping diperiksa (subset yang dibutuhkan; tidak mengubah lp_dm_linear_spec_t/dmx_mapping_t) */
typedef struct {
    char partition_name[LPV_NAME_MAX];
    char source_block_device[LPV_NAME_MAX];
    uint64_t logical_start_sector;
    uint64_t length_sectors;
    uint64_t source_offset_sectors;
    uint32_t target_type;        /* LP_TARGET_TYPE_LINEAR=0 */
    uint32_t validated;          /* parser-validated==1 */
    uint32_t read_only;          /* stock READONLY==1 (bila diisi; dari parser attr) */
} lpv_mapping_t;

typedef enum {
    LPV_OK=0, LPV_ERR_INPUT, LPV_ERR_EMPTY, LPV_ERR_COUNT, LPV_ERR_NAME, LPV_ERR_SOURCE, LPV_ERR_TARGET,
    LPV_ERR_RANGE, LPV_ERR_OVERFLOW, LPV_ERR_DUP, LPV_ERR_ORDER, LPV_ERR_LOGICAL_OVERLAP, LPV_ERR_SOURCE_OVERLAP,
    LPV_ERR_OUT_OF_SOURCE, LPV_ERR_BELOW_FIRST_SECTOR, LPV_ERR_NOT_READONLY, LPV_ERR_NOT_VALIDATED,
    LPV_ERR_PIPELINE, LPV_ERR_MAPPING_COUNT, LPV_ERR_TRUTH_MISMATCH, LPV_ERR_SERIALIZE
} lpv_status_t;

/* pipeline-level inputs */
typedef struct {
    int pipeline_status;       /* NLP_SUCCESS==0 required */
    uint32_t mapping_count;    /* MAP-13 mapping_count */
    uint32_t num_mappings;     /* lp_result.num_mappings */
    const lpv_mapping_t *maps;
    size_t num_maps;           /* actual array len */
    int expect_truth;          /* 1 → compare MAP-06B exactly (6) */
} lpv_input_t;

/* independent checked validation. fail-closed; no recompute-parser; no partial; no DM. */
lpv_status_t lpv_validate(const lpv_input_t *in);
const char *lpv_status_str(lpv_status_t st);

/* expected dm-linear string independent ground truth (for serializer check). caller passes rendered. */
lpv_status_t lpv_check_serialized_linear(const lpv_mapping_t *m, const char *rendered);

#ifdef __cplusplus
}
#endif
#endif
