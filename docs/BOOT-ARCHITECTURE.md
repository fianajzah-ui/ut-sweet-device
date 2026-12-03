# BOOT-ARCHITECTURE

## Target (NO HALIUM)
```mermaid
flowchart TD
  ABL[ABL / Qualcomm bootloader] --> BI[Android boot.img hv2]
  BI --> K[Mainline Kernel v7.2]
  K --> I[Native Ubuntu Touch Initramfs /init]
  I --> BD[Block Device Discovery MAP-11]
  BD --> LR[LP Metadata Reader MAP-12]
  LR --> LP[LP Parser MAP-08]
  LP --> MP[MAP-13 Pipeline]
  MP --> DM[Device Mapper MAP-14 mock-only executor]
  DM --> UD[UTROOT Discovery MAP-16]
  UD --> R[ext4 LABEL=UTROOT rootfs]
  R --> SR[switch_root]
  SR --> INIT[Ubuntu Touch /sbin/init]
```
**Tidak mengklaim seluruh alur runtime.**

## Komponen
- **ABL:** Android boot image hv2 `ANDROID!` p4096; **ABL sweet source NOT FOUND LOCALLY; sweet ABL UNPROVEN;** `DtboNeed`/`dtbo_idx`/`ApplyOverlay` generic PARTIAL; no `fastboot boot` proof (**MAP-19B `UNPROVEN`**); **no `pmOS_root`.**
- **Kernel v7.2:** raw `Image`/gzip `Image`,not `vmlinuz.efi`; DTB `sm7150-xiaomi-sweet.dtb`; `CONFIG_BLK_DEV_INITRD`,`CONFIG_DEVTMPFS*`,`CONFIG_EXT4_FS`,`CONFIG_BLK_DEV_DM`,`CONFIG_BLK_DEV_DM_BUILTIN`,`dm-linear.o`,no `CONFIG_DM_VERITY`,no `CONFIG_BLK_DEV_LOOP`. runtime `UNPROVEN`.
- **Native initramfs:** `scripts/initramfs/init`,`scripts/build-initramfs.sh`; `UTROOT`,`ext4`,no `ubuntu.img`/loop/fsck; `LABEL=UTROOT`,`root=LABEL=UTROOT`,`rootwait`.
- **Native LP:** MAP-06B stock `super` LP10.0 verified; `native/lp-parser`(MAP-08)+`native/lp-reader`(12)+`native/block-discovery`(11)+`native/lp-pipeline`(13)+`native/dm-executor` mock-only(14)+`native/lp-validation`(15)+`native/utroot-discovery`(16). `super` not rootfs; `system/...` not UTROOT.
- **DM:** kernel support; **real DM executor NOT implemented; mock-only MAP-14; `/dev/mapper/control` runtime UNPROVEN.**
- **switch_root→`/sbin/init`.**

## AVB separate
`boot.img`+vbmeta stock verified; `boot-current` `INVALID BASELINE`; **device AVB enforcement `UNPROVEN`.**
