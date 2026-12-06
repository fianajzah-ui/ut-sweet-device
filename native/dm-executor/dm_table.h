/* MAP-14 — dm-linear table serialization. C99. NO HALIUM. no DM ioctl; no production backend. */
#ifndef NATIVE_DM_TABLE_H
#define NATIVE_DM_TABLE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define DMX_SECTOR_BYTES 512u
#define DMX_NAME_MAX 128u
#define DMX_TARGET_TYPE "linear"

/* satu mapping tervalidasi (subset dari MAP-08 `lp_dm_linear_spec_t`; tidak mengubah itu). */
typedef struct {
    char partition_name[DMX_NAME_MAX];   /* nama logical partition; safe */
    char source_block_device[DMX_NAME_MAX]; /* nama source; safe; bukan path; tidak disubstitusi di sini */
    uint64_t logical_start_sector;       /* 512 */
    uint64_t length_sectors;             /* 512; !=0 */
    uint64_t source_offset_sectors;      /* 512 */
    uint32_t target_type;                /* LP_TARGET_TYPE_LINEAR=0 only */
    uint32_t validated;                  /* parser-validated==1 */
} dmx_mapping_t;

/* serialisasi satu baris dm-linear:
 * "<logical_start_sector> <length_sectors> linear <source_block_device> <source_offset_sectors>\n"
 * caller buffer; NUL; no truncation-as-success; overflow-safe; name token-safe. */
int dmx_render_linear(const dmx_mapping_t *m, char *out, size_t out_cap, size_t *out_len);

/* validasi nama aman (no token injection; no '/'; no whitespace; no NUL inside; len<max). */
int dmx_name_ok(const char *s, size_t maxlen);

#ifdef __cplusplus
}
#endif
#endif
