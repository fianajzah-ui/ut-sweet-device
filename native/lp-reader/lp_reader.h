/* MAP-12 — native read-only LP metadata reader. C99. NO HALIUM. no liblp/libdevmapper/dmsetup/Android.
 * Menghubungkan MAP-11 discovery → MAP-08 `lp_reader_t`. Tidak membuka/membaca block device; tidak write;
 * tidak mengubah shared file offset; tidak DM; tidak mount; tidak repair/fallback. */
#ifndef NATIVE_LP_READER_H
#define NATIVE_LP_READER_H

#include <stddef.h>
#include <stdint.h>
#include "../lp-parser/lp_metadata.h"   /* `lp_reader_t`,`lp_read_fn` — tidak diubah */

#ifdef __cplusplus
extern "C" {
#endif

/* status reader */
typedef enum {
    LPR_OK = 0,
    LPR_ERR_NULL,         /* NULL arg */
    LPR_ERR_SOURCE,       /* source invalid / backend missing */
    LPR_ERR_IO,           /* I/O error (non-EINTR) */
    LPR_ERR_PERMISSION,   /* permission denied */
    LPR_ERR_EINTR_RETRY_EXCEEDED,
    LPR_ERR_SHORT_READ,   /* tidak sepenuhnya terbaca */
    LPR_ERR_EOF,          /* EOF sebelum len terpenuhi */
    LPR_ERR_BOUNDS,       /* offset+len keluar dari size */
    LPR_ERR_OFFSET,       /* offset invalid */
    LPR_ERR_OVERFLOW,     /* integer overflow */
    LPR_ERR_LEN_ZERO,     /* hmm: len==0 → LPR_OK no-op; reserved */
    LPR_ERR_BUFFER,       /* buffer invalid */
    LPR_ERR_NOT_REGULAR,  /* backend test menolak bukan regular file */
    LPR_ERR_WRITE_DENIED  /* backend tidak pernah write */
} lpr_status_t;

/* raw read callback read-only. Mengembalikan jumlah byte dibaca (>=0), atau LPR_EINTR (-2), atau LPR_RAW_ERR (-1). Tidak write. */
#define LPR_EINTR (-2)
#define LPR_RAW_ERR (-1)
typedef int (*lpr_raw_read_fn)(void *ctx, uint64_t offset, uint8_t *buf, size_t len);

/* pembaca tervalidasi read-only */
typedef struct {
    lpr_raw_read_fn raw_read;
    void *ctx;
    uint64_t size;            /* ukuran source (byte); 0 bila tak diketahui→wajib bound terpisah; di sini bound check aktif bila size!=0 */
    uint32_t max_eintr_retries;
} lpr_t;

/* buat lp_reader_t kompatibel MAP-08 */
void lpr_make_lp_reader(const lpr_t *r, lp_reader_t *out);

/* `lp_read_fn` yang dipakai MAP-08. read-only; no shared offset; no partial-as-success; no fallback. */
int lpr_lp_read(void *ctx, uint64_t offset, void *buf, size_t len);

/* API eksplisit status */
lpr_status_t lpr_read_at(const lpr_t *r, uint64_t offset, void *buf, size_t len);

/* ---- backend pengujian: synthetic in-memory (bukan block) ---- */
typedef struct { const uint8_t *data; uint64_t size; } lpr_mem_t;
int lpr_mem_raw_read(void *ctx, uint64_t offset, uint8_t *buf, size_t len);

/* ---- backend pengujian: regular file read-only (POSIX pread; tidak block; tidak write) ---- */
typedef struct { int fd; uint64_t size; } lpr_file_t;
int lpr_file_raw_read(void *ctx, uint64_t offset, uint8_t *buf, size_t len); /* `fd` sudah O_RDONLY oleh caller; S_ISREG dicek di test */
lpr_status_t lpr_file_open_ro_regular(const char *path, lpr_file_t *out);     /* hanya REGULAR file; tidak block; O_RDONLY; not used on device */
void lpr_file_close(lpr_file_t *f);

/* ---- backend pengujian: scripted (EINTR/short/IO deterministik) ---- */
typedef int (*lpr_script_fn)(void *ctx, uint64_t offset, uint8_t *buf, size_t len, unsigned call_no);
typedef struct { lpr_script_fn fn; void *inner; unsigned call_no; } lpr_script_t;
int lpr_script_raw_read(void *ctx, uint64_t offset, uint8_t *buf, size_t len);

/* ---- produksi (tidak dipakai MAP-12 untuk membuka device) ---- */
/* `lp_reader_t` output; source verified O_RDONLY + matching major/minor adalah tanggung jawab pemanggil/MAP-11; reader ini tidak membuka apa pun. */

const char *lpr_status_str(lpr_status_t st);

#ifdef __cplusplus
}
#endif
#endif
