/* MAP-10 — komponen integrasi terpisah. Render mapping SPEC → dm-linear table TEXT (read-only output).
 * TIDAK memanggil Device Mapper; tidak ada ioctl; tidak membaca block device; tidak memodifikasi `scripts/initramfs/init`. */
#ifndef NATIVE_DP_RENDER_H
#define NATIVE_DP_RENDER_H
#include "../lp_metadata.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Render satu `lp_dm_linear_spec_t` (sudah divalidasi parser) ke format tabel dm-linear:
 *   "<start_sector> <length_sectors> linear <source_block_device> <source_offset_sectors>\n"
 * `source_block_device` = NAMA dari LpMetadataBlockDevice (mis. "super"); path runtime disubstitusi komponen terpisah, TIDAK di sini.
 * Output hanya teks; tidak mengeksekusi. Return 0 ok, non-zero error; caller buffer bounded. */
int native_dp_render_dm_linear(const lp_dm_linear_spec_t *spec, char *out, size_t out_cap, size_t *out_len);

#ifdef __cplusplus
}
#endif
#endif
