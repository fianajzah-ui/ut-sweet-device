# MAP-UBOOT-18 — DRY-RUN VALIDATION

`sh scripts/map-uboot-18-dry-run.sh --dry-run` executed read-only. **No writes, no `fastboot flash/erase/boot`, no GPT, no format, no reboot, no device change, no repo source change.**

```
MAP-UBOOT-18 dry-run (read-only). dry_run=1 no_device_write=1 no_flash=1 no_reboot=1
PASS device=sweet
PASS model=M2101K6G
PASS U1 present .../u-boot-sm7150-xiaomi-sweet.img
PASS U1 size 626688
PASS ANDROID!
PASS header_version=0
PASS page_size=4096
SHA256 e6c05bbd15c7967e6f3b2ef9c9e1c926b51b29c1c9c384d96eeed4317c2ee446  .../u-boot-sm7150-xiaomi-sweet.img
PASS ESP artifact present .../esp.img
PASS ESP 64MiB
SHA256 a73d023d5a96e1b071d75203a86c34732b1eb070567a85dcd305f2de9165610d  .../esp.img
UNPROVEN ESP-on-device C12A7328 FAT32 not verified read-only here
UNPROVEN GPT primary+backup CRC snapshot not re-verified; no GPT write
FAIL no ext4 LABEL=UTROOT (UTROOT 6GiB not created in read-only dry-run)
UNPROVEN full checksummed backup + GPT snapshot + tested MIUI14 recovery NOT verified
ro.boot.flash.locked=0
ro.boot.vbmeta.device_state=unlocked
ro.boot.verifiedbootstate=orange
UNPROVEN ABL->U1 + AVB for U1+ESP+UTROOT not proven
UNPROVEN boot sde49 stock restore verified backup not confirmed
SUMMARY PASS=9 FAIL=1 UNPROVEN=5 dry_run=1 no_writes=1
DESTRUCTIVE STEPS NOT EXECUTED (need explicit permission + docs/00 + backup + recovery): fastboot boot, fastboot flash boot, GPT edit, FAT32 format, UTROOT format, userdata write, reboot.
```

Stock boot partition NOT probed for U1; `boot sde49` not verified unchanged; not claimed.
