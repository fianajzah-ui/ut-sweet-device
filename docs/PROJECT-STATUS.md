# PROJECT-STATUS

**Native Mainline NO HALIUM; not claiming runtime boot.** Klasifikasi.

> Catatan eksplisit: proyek ini **bukan Halium**. Target UTROOT adalah Ubuntu Touch mainline (Lomiri) pada rootfs `ext4` berlabel `UTROOT`. Jangan pakai asumsi path Halium (`/data/ubuntu`, `halium-rootfs`, `android-rootfs.img`, LXC Android container) kecuali dibuktikan oleh log/device nyata.

## Kernel
v7.2 `fd78d179…`,`c260b3af…`,LLVM18.1.3,`7.1.0-sm7150+`,`BOOT_*`,no change; **build artifact available `Image`/`vmlinuz`/`vmlinuz.efi`,`sm7150-xiaomi-sweet.dtb`,modules; runtime boot `UNPROVEN`.** not build kita.

## MAP-01→20
Audits in `docs/audit/`. Summary:
- MAP-01(G) stock sweet + firmware; MAP-01E/F **boot-current AVB BLOCKED→diagnosis**; `V14.0.2.0.TKFIDXM`.
- MAP-02 `FEASIBLE WITH BLOCKERS`; MAP-03 `PARTIALLY READY`; MAP-04 `ARCHITECTURE PARTIALLY READY`.
- MAP-05 `SPECIFICATION PARTIALLY READY`; MAP-06+06A `SUPER IMAGE FOUND`+06B **`LP METADATA FULLY VERIFIED`**.
- MAP-07 `PARTIALLY READY`; **MAP-08 `PARTIALLY IMPLEMENTED`;** **MAP-09 `PASS` 160/160 synthetic+sanitizer;** **MAP-10 `PARTIALLY INTEGRATED`;**
- **MAP-11 `PARTIALLY READY` 64/64;** **MAP-12 `PARTIALLY READY` 39/39;** **MAP-13 `PARTIALLY READY` 22/22;** **MAP-14 `PARTIALLY READY` mock-only 58/58;** **MAP-15 `PARTIALLY READY` 36/36;** **MAP-16 `PARTIALLY READY` 29/29 `UTROOT` not proven;** **MAP-17 `PARTIALLY READY` canonical `UTROOT` recommended `pmOS_root` conflict;** **MAP-18 `PARTIALLY READY` `UTROOT` applied;** **MAP-19 `PARTIALLY READY`;** **MAP-19A `PARTIALLY READY`;** **MAP-19B `UNPROVEN`;** **MAP-20 `PARTIALLY READY` `NO SAFE LOCATION PROVEN`.**
- regression MAP-09 160 + MAP-11 64 + MAP-12 39 + MAP-13 22 + MAP-14 58 + MAP-15 36 + MAP-16 29 + MAP-18 contract `PASS`. **not runtime.**

## Initramfs
`scripts/initramfs/init`,`build-initramfs.sh`,`UTROOT`,`ext4`,`switch_root→/sbin/init`; **not built kita; `UTROOT` not stock; `pmOS_root` legacy; no runtime; no mount.** `native/*`. `ci-rd.cpio` adalah referensi legacy (Halium-era), bukan bagian final/aktif dari build mainline UTROOT ini.

## Rootfs
**MAP-19 `PARTIALLY READY`; actual `UTROOT` rootfs `NOT FOUND LOCALLY`; not built kita; `mke2fs` not run; `/sbin/init` actual not; no runtime.**

## AVB
Stock `images/boot.img` `VERIFIED`; `vbmeta` `SHA256_RSA2048` `VERIFIED`; `vbmeta_system`; `dtbo` `1cc3dfe2`; `boot` `8178fa32` match stock; **`boot-current` `INVALID BASELINE`;** appended `NONE`≠AVB off; **device AVB enforcement `UNPROVEN`.** no AVB change.

## Bootloader
**`fastboot boot` client syntax `VERIFIED`; sweet bootloader support `UNPROVEN`; ABL sweet source `NOT FOUND LOCALLY`; `FASTBOOT_BOOT_BLACK_SCREEN` no `OKAY`; `UNPROVEN`.** recovery `PARTIAL`. no flash kita.

## Storage
**MAP-20 `PARTIALLY READY`; `NO SAFE LOCATION PROVEN`.** no `UTROOT` location; no partition change; no userdata; no microSD. `super` LP verified but no `UTROOT`.

## First Boot readiness
**`BLOCKED`/`UNPROVEN`.** no runtime; no `UTROOT` actual; no safe storage; AVB `UNPROVEN`; bootloader `UNPROVEN`; recovery `PARTIAL`. no temporary-boot claim. not started.

## First Boot (not performed)
**not started; no `fastboot boot`,no `fastboot flash`,no reboot.** Experimental method still needs **image compatibility proof, recovery readiness, AVB evaluation, explicit user approval.** `boot-current` not baseline; stock `images/boot.img` reference; no AVB bypass; no `pmOS_root`.

## UTROOT homescreen touch diagnosis (device-verified progress)
See `docs/UTROOT-HOMESCREEN-TOUCH-PROGRESS.md`: homescreen reached, Wizard touch OK, touchscreen/cursor position path healthy, homescreen edge-gesture break localized below QML gates (Mir/TouchRegistry → `SwipeArea`), shell-state-log v1 bug + v2 repair, diagnostic v5/v6 capture lessons, touch probe v1 design + reading guide. Runtime app/keyboard health still `UNPROVEN`.
