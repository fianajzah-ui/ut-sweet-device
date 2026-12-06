/* MAP-16 — Native Ubuntu Touch UTROOT discovery. READ-ONLY discovery-only. NO HALIUM.
 * Candidate enumeration → device identity → filesystem metadata inspection → LABEL=UTROOT + ext4 → uniqueness → result.
 * ext4 + label "UTROOT". No mount; no fsck; no mkfs/tune2fs/e2label/resize2fs; no superblock read; no block open; no physical;
 * no mknod; no create/change partition; no userdata/microSD/loop/ubuntu.img fallback; no DM; no Halium; no global state. */
#ifndef NATIVE_UTROOT_DISCOVERY_H
#define NATIVE_UTROOT_DISCOVERY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UTD_LABEL "UTROOT"
#define UTD_FSTYPE "ext4"
#define UTD_NAME_MAX 128u
#define UTD_UUID_MAX 64u
#define UTD_PATH_MAX 256u

/* NOTE repo `scripts/initramfs/init` saat ini `LABEL_WANTED=pmOS_root`; desain doc `UTROOT`. MAP-16 target `UTROOT`; tidak mengubah source. */

typedef enum {
    UTD_OK=0,                 /* satu kandidat valid UTROOT ext4 */
    UTD_NOT_FOUND,            /* tak ada kandidat valid */
    UTD_AMBIGUOUS,            /* >1 kandidat UTROOT valid → no pick; candidate enumeration ambiguous */
    UTD_INVALID_INPUT,
    UTD_METADATA_UNAVAILABLE, /* fs metadata inspection gagal/tak lengkap */
    UTD_PERMISSION,           /* permission denied */
    UTD_IO_ERROR,             /* I/O error; bukan NOT_FOUND */
    UTD_UNSUPPORTED_FS,       /* bukan ext4 */
    UTD_WRONG_LABEL,          /* label bukan UTROOT */
    UTD_CANDIDATE_MISMATCH,   /* device identity mismatch */
    UTD_INVALID_DEVICE,       /* id invalid / size 0 / not block / forbidden class */
    UTD_ERROR                 /* penyebab lain; tidak kehilangan penyebab */
} utd_status_t;

/* kelas kandidat untuk reject eksplisit */
typedef enum { UTD_CLASS_BLOCK=0, UTD_CLASS_USERDATA, UTD_CLASS_MICROSD, UTD_CLASS_LOOP, UTD_CLASS_UBUNTU_IMG, UTD_CLASS_ANDROID_LOGICAL, UTD_CLASS_UNKNOWN } utd_class_t;

typedef struct {
    /* identitas */
    char device_name[UTD_NAME_MAX];      /* kernel name / identifier (tidak diasumsikan path) */
    char device_path[UTD_PATH_MAX];      /* path dari provider tervalidasi; boleh kosong bila tak dapat diverifikasi */
    uint32_t major; uint32_t minor;      /* 0,0 invalid bila belum diketahui → set has_id */
    int has_id;                          /* identity tersedia */
    uint64_t size_bytes;                 /* !=0 */
    int read_only;                       /* opsional; -1 unknown */
    utd_class_t klass;                   /* kelas; forbidden ditolak */
    int device_matches;                  /* identity match provider */
    /* filesystem metadata (dari backend; synthetic; tidak dibaca dari block) */
    int fs_metadata_ok;                  /* inspection berhasil & lengkap */
    char fs_type[UTD_NAME_MAX];          /* "ext4" */
    char fs_label[UTD_NAME_MAX];         /* "UTROOT" */
    char fs_uuid[UTD_UUID_MAX];          /* opsional; tak diarang */
    int has_uuid;
    utd_status_t candidate_error; /* provider-reported error; not collapsed to NOT_FOUND */
} utd_candidate_t;

typedef struct { utd_status_t last_error; int count; } utd_inspect_info_t;

/* abstraksi filesystem metadata provider (synthetic; tidak membuka block; read-only) */
typedef int (*utd_fs_inspect_fn)(void *ctx, const utd_candidate_t *cand, utd_candidate_t *out); /* 0 ok, set fs_*; nonzero error */

/* output hasil */
typedef struct {
    utd_status_t status;
    utd_candidate_t chosen;   /* bila UTD_OK */
    int chosen_valid;
    size_t num_seen;
    size_t num_valid_utroot;  /* ==1 bila OK; >1→AMBIGUOUS */
    utd_status_t candidate_error; /* penyebab kandidat (tidak kehilangan penyebab) */
} utd_result_t;

/* validasi satu kandidat → status */
utd_status_t utd_validate_candidate(const utd_candidate_t *cand);

/* scan daftar kandidat (caller-enumerated; dari provider MAP-11/14 read-only). no open block; fail-closed; no silent pick. */
utd_status_t utd_scan(const utd_candidate_t *cands, size_t num_cands, utd_result_t *out);

const char *utd_status_str(utd_status_t st);

#ifdef __cplusplus
}
#endif
#endif
