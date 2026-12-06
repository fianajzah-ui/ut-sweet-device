/* MAP-13 — native pipeline adapter. READ-ONLY. NO HALIUM.
 * Sysfs Discovery (MAP-11) → Candidate Validation → Read-Only Reader (MAP-12) → LP Parser (MAP-08) → Validated Mapping Spec.
 * Tidak mengubah komponen lama; tidak membuat parser kedua; tidak DM; tidak membuka block device; tidak write; tidak global state.
 * MAP-10 `native_dp_render` tetap terpisah; tidak diubah; tidak dipanggil; renderer bukan DM executor. */
#ifndef NATIVE_LP_PIPELINE_H
#define NATIVE_LP_PIPELINE_H

#include <stddef.h>
#include <stdint.h>
#include "../block-discovery/block_discovery.h"   /* `bd_candidate_t`,`bd_status_t`,`bd_fs_t`,`bd_scan_super` */
#include "../lp-reader/lp_reader.h"               /* `lpr_t`,`lpr_make_lp_reader`,`lpr_read_at`,`lp_reader_t` */
#include "../lp-parser/lp_metadata.h"             /* `lp_buffers_t`,`lp_result_t`,`lp_parse_and_map`,`lp_dm_linear_spec_t`,`lp_status_t` */

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    NLP_SUCCESS = 0,           /* parser LP_OK; mapping lengkap */
    NLP_INVALID_INPUT,         /* arg invalid */
    NLP_DISCOVERY_NOT_FOUND,   /* no `super` */
    NLP_DISCOVERY_AMBIGUOUS,   /* >1 kandidat valid */
    NLP_DISCOVERY_INVALID,     /* incomplete/invalid kandidat */
    NLP_DISCOVERY_PERMISSION,  /* sysfs permission */
    NLP_DISCOVERY_IO_ERROR,    /* sysfs I/O */
    NLP_READER_ERROR,          /* read-only reader error */
    NLP_PARSER_ERROR,          /* MAP-08 `lp_status_t` (lihat `lp_error`); fail-closed no mapping */
    NLP_OUTPUT_INCOMPLETE      /* no partial */
} nlp_status_t;

/* pabrik reader read-only per kandidat (tidak membuka block di pipeline; tidak write; dipanggil hanya bila FOUND). */
typedef int (*nlp_reader_factory_fn)(void *ctx, const bd_candidate_t *cand, lpr_t *out_reader);
typedef void (*nlp_reader_destroy_fn)(void *ctx, lpr_t *reader);   /* cleanup read-only (mis. tutup fd test); boleh NULL */

typedef struct {
    /* discovery MAP-11 */
    bd_fs_t fs;
    const char *sysfs_block_dir;   /* mis. "/sys/class/block" */
    const char *devnode_root;      /* mis. "/dev" */
    const char *want_partname;     /* mis. "super" */
    bd_candidate_t *disc_store;    /* buffer caller untuk hasil discovery */
    size_t disc_cap;
    /* reader MAP-12 (read-only; synthetic atau produksi; pipeline tidak membuka block sendiri) */
    nlp_reader_factory_fn reader_factory;   /* wajib */
    void *reader_factory_ctx;
    nlp_reader_destroy_fn reader_destroy;   /* opsional */
    /* buffer caller untuk parser MAP-08 (ownership caller) */
    lp_buffers_t lp_buffers;
} nlp_config_t;

typedef struct {
    nlp_status_t status;
    bd_status_t discovery_status;    /* dari MAP-11 */
    bd_candidate_t candidate;        /* kandidat terpilih bila FOUND */
    int candidate_valid;
    lpr_status_t reader_status;      /* error MAP-12 terakhir bila READER_ERROR (best-effort) */
    lp_status_t lp_error;            /* `LP_ERR_*` bila PARSER_ERROR */
    lp_result_t lp_result;           /* hasil parser; pointer output buffer milik caller */
    uint32_t mapping_count;          /* == lp_result.num_mappings; 0 bila gagal */
} nlp_output_t;

/* jalankan pipeline. Tidak ada global state; tidak ada alloc; cleanup selalu (sukses/gagal); no partial mapping. */
nlp_status_t nlp_run(const nlp_config_t *cfg, nlp_output_t *out);

const char *nlp_status_str(nlp_status_t st);

#ifdef __cplusplus
}
#endif
#endif
