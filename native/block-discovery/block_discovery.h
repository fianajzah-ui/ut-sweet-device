/* MAP-11 — native block-device discovery (sysfs). READ-ONLY. C99. NO HALIUM.
 * Tidak membaca/membuka block device; tidak ada DM; tidak ada mount; tidak ada liblp/libdevmapper/dmsetup/Android.
 * Memisahkan discovery sysfs → validasi identitas kandidat → resolusi device node → (LP parsing, terpisah; tidak dipanggil). */
#ifndef NATIVE_BLOCK_DISCOVERY_H
#define NATIVE_BLOCK_DISCOVERY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BD_NAME_MAX 128
#define BD_PATH_MAX 256
#define BD_UEVENT_MAX 1024
#define BD_MAX_CANDIDATES 64

/* status kandidat (fail-closed) */
typedef enum {
    BD_OK = 0,          /* kandidat valid */
    BD_NOT_FOUND,       /* tak ada kandidat super */
    BD_AMBIGUOUS,       /* >1 kandidat valid */
    BD_INCOMPLETE,      /* info sysfs kurang */
    BD_INVALID,         /* major/minor/nama/size invalid */
    BD_MISMATCH,        /* device node tidak cocok */
    BD_PERMISSION,      /* permission/I-O error sysfs */
    BD_IO_ERROR
} bd_status_t;

typedef enum { BD_RO_UNKNOWN=-1, BD_RO_RW=0, BD_RO_RO=1 } bd_ro_t;

/* hasil discovery satu kandidat */
typedef struct {
    char kernel_name[BD_NAME_MAX];   /* nama kernel block (mis. sda5); tidak diasumsikan */
    char sysfs_path[BD_PATH_MAX];    /* /sys/class/block/<name> atau /sys/dev/block/<maj:min> */
    uint32_t major;
    uint32_t minor;
    uint64_t size_sectors;           /* satuan sysfs `size`: 512-byte sectors */
    uint64_t size_bytes;             /* size_sectors * 512; checked */
    int is_partition;                /* file `partition` ada & !=0 */
    int has_partname;                /* uevent memiliki PARTNAME */
    char partname[BD_NAME_MAX];      /* PARTNAME=... */
    uint32_t partition_number;       /* file `partition`, jika ada */
    bd_ro_t read_only;               /* file `ro`, jika ada */
    /* device node resolution (terpisah; tidak dibuat; tidak dibaca) */
    char devnode_path[BD_PATH_MAX];  /* kandidat path; kosong bila tak dapat diverifikasi */
    int devnode_found;
    int devnode_is_block;
    uint32_t devnode_major;
    uint32_t devnode_minor;
    int devnode_matches;             /* node block + major/minor == sysfs */
    bd_status_t status;
    int identity_super;              /* hanya PARTNAME=super (+ bukan ukuran/nama-kernel) */
} bd_candidate_t;

/* agregat hasil scan */
typedef struct {
    size_t num_entries;      /* entri sysfs dilihat */
    size_t num_super_found;  /* kandidat identity_super valid */
    bd_status_t status;      /* NOT_FOUND/FOUND(OK)/AMBIGUOUS/INCOMPLETE/... global */
    bd_candidate_t *candidates; /* buffer caller (super kandidat + invalid) */
    size_t cap;
    size_t num_candidates;   /* jumlah yang ditulis */
} bd_scan_result_t;

/* ---- abstraksi filesystem read-only (untuk produksi sysfs & synthetic fixture) ---- */
/* return 0 ok; nonzero BD_PERMISSION/BD_IO_ERROR. Tidak ada write; tidak ada buka block. */
typedef struct {
    void *ctx;
    /* daftar nama dalam `dir`; callback `emit(ctx,name)`. return 0 ok, nonzero error. */
    int (*list_dir)(void *ctx, const char *dir, int (*emit)(void *emit_ctx, const char *name), void *emit_ctx);
    /* baca file kecil teks (sysfs); return 0 ok; cap batas; out_len. nonzero error. */
    int (*read_file)(void *ctx, const char *path, char *buf, size_t cap, size_t *out_len);
    /* resolusi device node read-only: cek node `path` adalah block device & major/minor.
     * return 0 ok (node ditemukan), nonzero not-found/error. Tidak membaca isi node. */
    int (*stat_node)(void *ctx, const char *path, int *is_block, uint32_t *major, uint32_t *minor);
} bd_fs_t;

/* ---- parsers murni (tak menyentuh device) ---- */
int bd_parse_u64_dec(const char *s, uint64_t *out);      /* decimal strict; overflow→err */
int bd_parse_major_minor(const char *s, uint32_t *major, uint32_t *minor); /* "maj:min" */
int bd_parse_dev(const char *s, uint32_t *major, uint32_t *minor);
int bd_parse_ro(const char *s, bd_ro_t *out);
/* parse sysfs uevent (baris KEY=VALUE). PARTNAME/DEVNAME/MAJOR/MINOR read-only di `dev`; PARTNAME/DEVNAME di uevent; tidak menyimpulkan. */
int bd_parse_uevent(const char *txt, bd_candidate_t *c /*fields disentuh*/);

/* scan /sys/class/block (atau /sys/dev/block). Read-only. Pilih PARTNAME=super. fail-closed. */
bd_status_t bd_scan_super(const bd_fs_t *fs,
                          const char *sysfs_block_dir,   /* mis. "/sys/class/block" */
                          const char *devnode_root,      /* mis. "/dev" (opsional; tidak dibuat) */
                          const char *want_partname,     /* mis. "super" */
                          bd_scan_result_t *out);

/* resolusi device node read-only untuk kandidat (mis. <devnode_root>/<kernel_name> atau by-name). tidak dibuat. */
void bd_resolve_devnode(const bd_fs_t *fs, const char *devnode_root, const char *kernel_name, bd_candidate_t *c);

const char *bd_status_str(bd_status_t st);

#ifdef __cplusplus
}
#endif
#endif
