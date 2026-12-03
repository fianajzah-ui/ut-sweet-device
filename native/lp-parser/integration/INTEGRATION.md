# MAP-10 — Native Initramfs Integration (separate component; READ-ONLY; no build/flash)

Target `ABL→Android boot.img→Kernel v7.2→Native UT Initramfs→Dynamic Partition Discovery→LP Parser→Device Mapper→UTROOT→switch_root→Ubuntu Touch`. **NO HALIUM; no `rd-prebuilt`; no `liblp`/`libdevmapper`/`dmsetup`.**

## Tanggung jawab dipisahkan (jangan digabung)
1. **Block-device discovery** (initramfs/shell/helper terpisah; menemukan kandidat `super` read-only; **no hardcoded device path; no microSD; no `userdata`-root; no A/B; no block read di sini**).
2. **LP metadata parsing** `native/lp-parser/lp_metadata.{h,c}` (`lp_parse_and_map`,read-only `lp_reader_t`,`lp_read_fn`). **Tidak** menyentuh Device Mapper.
3. **Mapping specification** `lp_dm_linear_spec_t`.
4. **Rendering** `integration/native_dp_render.{h,c}` `native_dp_render_dm_linear()` → **teks** `start length linear <srcname> <offset>`; **tidak eksekusi**; `source_block_device`=nama,path runtime disubstitusi langkah 4 terpisah.
5. **Device Mapper execution** **terpisah, belum diimplementasikan; no ioctl/`dmsetup`; no mapping.**
6. **UTROOT discovery + validasi filesystem** **terpisah** `LABEL=UTROOT`,`TYPE=ext4`,`blkid`,`stat -L`; **UTROOT not stock; not created.**
7. **mount + `switch_root`** `scripts/initramfs/init` MAP-04; **tidak mengubah `scripts/initramfs/init`.**

## Urutan boot (rencana; NOT runtime PASS)
1 Kernel→native `/init`. 2 Initramfs mount `/proc`,`/sys`,`/dev`,devtmpfs (`CONFIG_DEVTMPFS*`),preflight. 3 Block-device discovery. 4 Identifikasi kandidat `super` read-only. 5 **LP parser** read-only geometry+metadata+checksum+4-copy+tables. 6 Validasi output `num_mappings>0`,`validated`. 7 Render spec; **masking komponen DM terpisah** (no execution kita). 8 DM terpisah (future; no kita). 9 `UTROOT` terpisah. 10 validasi `/sbin/init`,ext4; `mount ro→remount,rw`. 11 `switch_root`. **Jangan menganggap runtime.**

## Parser interface
`lp_reader_t{read,ctx,size}`,`lp_read_fn`,`lp_buffers_t`,`lp_parse_and_map()`,`lp_status_t`,`lp_dm_linear_spec_t`,`LP_*` constants; error `LP_ERR_*`; `num_mappings=0` on fail; **fail-closed; no partial.** `native_dp_render_dm_linear(spec,out,cap,&len)`.

## Dependency nyata ARM64
**C99; own SHA-256; no libc extras beyond `<string.h>`;** no `liblp`,`libdevmapper`,`dmsetup`,Android runtime,Halium,external network,dynamic big alloc; read-only; bounded. **Toolchain available locally** `aarch64-linux-android-gcc`(NDK r30),`clang`,`ld.lld`,`aarch64-linux-android`; production `lp_metadata.c`+`sha256.c` compile to Android aarch64 `.o` scratch (**not** production initramfs binary; target-Linux-ARM64 static/dynamic linker/libc choice UNPROVEN; no external download; **not claim production ARM64 binary**). `native_dp_render.c` same. **initramfs userspace** `sh`,busybox,`blkid`,`libblkid`,`libc`,`ld-linux-aarch64`,`mount`,`switch_root`,`stat`,`mkdir`,`sleep`,`cat`,`tr`,`umount`,`blkid` (MAP-04 `scripts/build-initramfs.sh`; not this component); block-device discovery needs kernel drivers `CONFIG_SCSI_UFS*`,`CONFIG_BLK_DEV_DM*`,`dm-linear`,`CONFIG_BLK_DEV_INITRD`,`CONFIG_DEVTMPFS*`,`CONFIG_EXT4_FS`.

## Blocker
Native **block-device discovery** not implemented; **Device Mapper executor not implemented** (no `libdevmapper`/`dmsetup` local-native; `dm-ioctl` UAPI but no native executor; `CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear.o`); `/dev/mapper/control` runtime UNPROVEN; `super` runtime node UNPROVEN; **production ARM64 initramfs binary not built (MAP-10 no build-prod; scratch object ok); target libc/linker not proven; `UTROOT` not created; no runtime.** `boot-current` AVB BLOCKED (not repeated); no kernel/pin change.
