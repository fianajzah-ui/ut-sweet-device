# Bootchain — Stock Sweet & Native Android v2

## Stock sweet (MAP-01..MAP-01G)
- Stock `boot-current.img` (`/sdcard/KOS-DIAG/boot-current.img`,134.217.728,`480282ad…c522`): `ANDROID!`,**hv2**,p4096,hdr1660,kernel18.156.950 gzip **4.14.190-perf**,ramdisk871.576,dtb3.276.863→end22.310.975 (**16 FDT**),`AVBf` appended,orig=voff22.315.008,vsize896,**`Algorithm NONE`** appended,hash`boot`,`image_size`22.257.664,digest`8178fa32…`,**digest mismatch→`boot-current` BLOCKED artifact-level**; gap57.344=sisaFDT14+FDT15+pad; `f491a9a7…`. FDT#11 `qcom,sdmmagpie`365/0 no sweet; **DTBO entry34 sweet**; `dtbo` byte-identical `b98c2ed6…`.
- Stock **`miui_SWEETIDGlobal_V14.0.2.0.TKFIDXM`** MIUI zip + Fastboot `.tgz`; **zip `boot.img` `boot`-digest `8178fa32…` VERIFIED**; `image_size==original==vbmeta_offset==22.257.664`.
- **`vbmeta.img`**8.192 **`SHA256_RSA2048`**auth320pk520 rollback0 Flags0 `avbtool1.2.0` + chain`vbmeta_system` + Hash`boot`/`dtbo` + hashtree; `vbmeta_system`4.096; **two layers appended `NONE` vs signed `vbmeta` partition;** `boot-current` vs zip `boot.img` distinct; **AVB enforcement runtime UNPROVEN.**
- `vendor_boot`/`init_boot` NOT FOUND; `vbmeta_vendor` NOT FOUND; `boot-current` not used to build; no AVB modify.
- **ABL `sweet` NOT FOUND LOCALLY;** generic Qualcomm `DtboNeed`,`dtbo_idx`,`GetDtboIdx`,`GetDtboNeeded`,`GetSocDtb`,`GetBoardDtb`,`ApplyOverlay`,`ufdt_apply_multi_overlay`,`androidboot.dtbo_idx` source PARTIAL; **ABL applies DTBO entry34 + enforcement UNPROVEN.**
- **Android boot image v2**: hv2 layout; raw `Image`/gzip `Image` payload kandidat; **`vmlinuz.efi`≠Android payload;** kernel v7.2 `Image`/`vmlinuz`; DTB bootloader/terpisah; `CONFIG_EFI_STUB` irrelevan; `CONFIG_ARM64_APPENDED_DTB*` no; hv2 size fit unproven runtime; **not `FEASIBLE` verified; `FEASIBLE WITH BLOCKERS`.**
- Native `scripts/initramfs/init`,`scripts/build-initramfs.sh`,**`LABEL=UTROOT`,`TYPE=ext4`,`switch_root`**,`no Halium`. Detail `docs/audit/`.
