# MAP-UBOOT-18A — SINGLE ZIP COMPRESSED INSTALLER BUILDER

Read-only w.r.t. source/pins/artifacts/device. **Built one output ZIP + manifest + checksum; tested `unzip -t`, streaming extraction, CHECK ONLY; NOT running INSTALL; no flash/format/GPT/userdata/reboot; no commit/push; no backup in ZIP; no artifact/pin change.** PASS/FAIL/UNPROVEN.

## Output
- `UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`, size **1,743,450,917**, sha256 **`ae7309d64c8e1e2309e0495fad22eae0ca8c26c8250d0865a7077cc0c89508db`**. `UT-SWEET-NATIVE-MAINLINE-INSTALLER.sha256`.
- internal `payload-manifest.json` (original_size,sha256,compression,extraction,in_esp per payload), `installer.sh`,`META-INF/...`. `payload-manifest` sizes verified streaming.
- source pins unchanged; no device backup.

## Artifacts collected (validated baseline; no rebuild)
| payload | orig size | sha256 | compressed(in zip) | status |
|---|---|---|---|---|
| U1 `payload/u-boot-sm7150-xiaomi-sweet.img` | 626688 | `e6c05bbd…446` | 540654 | `ANDROID!`v0 pin`f8c04469…@tauchgang` PASS |
| `payload/esp.img` | 67108864 | `a73d023d…610d` | 15206426 | FAT32 64MiB; needs real `C12A7328` target UNPROVEN |
| `payload/vmlinuz.efi` | 13038080 | `1fe3d262…bb` | 12926264 | kernel v7.2 EFI PASS-static |
| `payload/initramfs.cpio.gz` | 2023281 | `82f8ed7f…75ee` | 2019576 | native initramfs PASS-static |
| `payload/sm7150-xiaomi-sweet.dtb` | 93591 | `6f7a67ec…2cb` | 18233 | kernel sweet DTB PASS-static; U-Boot-DTB separate `43089b63…` |
| `payload/systemd-bootaa64.efi` | 163328 | `4d5f94e3…962` | 50505 | v255 aa64 PASS-static |
| `payload/ut-sweet-sweet-utroot.ext4` | **6442450944 (6 GiB)** | **`7ae7fa5eacfcfc781de436a3e0f0a9b3efeb95a3a0d48e1975421dab251135c0`** | 1712558296 | ext4 `LABEL="UTROOT"` `TYPE=ext4`,`UUID=99ed7248-c80e-4949-8488-704d7d658096`,`e2fsck -n clean` PASS-static; `/sbin/init` inside image not read (no `debugfs`/mount) UNPROVEN; **not `userdata` now** |
| `META-INF/com/google/android/update-binary` | 190552 | `f1f69355…a1da` | — | OrangeFox OF_BackupIMEI update-binary extracted; **32-bit ARM static; OFOX arm64 exec compat UNPROVEN** |
| `META-INF/com/google/android/updater-script` + `installer.sh` | small | — | — | generated; no backup; CHECK_ONLY default; INSTALL blocked |
**original_total=6,525,702,482; compressed_total_inzip=1,743,447,971; zip_file=1,743,450,917.**

## Compression choice
**ZIP standard DEFLATE level 9** (not `zstd`,`bzip2`,`lzma`/`xz`,`ppmd`,`store`-only) because OrangeFox/TWRP `unzip` reliably handles deflate; `.img`/`.ext4` compression streams; no rebuild; no artifact change. UTROOT ext4 compresses hugely. **OrangeFox exact zip parser + `update-binary` exec UNPROVEN.** No `mknod`.

## OrangeFox flashable structure
```
UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip
 META-INF/com/google/android/update-binary   (real OFOX binary; calls installer)
 META-INF/com/google/android/updater-script  (Edify: ui_print,package_extract_file,set_perm,run_program check-only; NOT executed)
 installer.sh                                (CHECK ONLY / INSTALL; no writes in check)
 payload-manifest.json
 payload/u-boot...img payload/esp.img payload/vmlinuz.efi payload/initramfs.cpio.gz payload/sm7150-xiaomi-sweet.dtb payload/systemd-bootaa64.efi payload/ut-sweet-sweet-utroot.ext4
```
`update-binary` args `$1 OUTFD $2 ZIP $3...`; real `update-binary` (from OF_BackupIMEI) execs `updater-script`; not proven flashable; **no backup inside.**

## CHECK ONLY vs INSTALL
- **Default CHECK ONLY** `installer.sh check-only`. **No writes, no format, no GPT, no flash, no reboot, no `mkfs`,no `mknod`.** checks `sweet`,`M2101K6G`,docs/00,`orange/unlocked/AVB0`,payload,size,sha256,target read-only,capacity,GPT,ESP `C12A7328`,`boot sde49`,`userdata`,`LABEL=UTROOT`,`root=`,`console`,`/dev/console`,recovery.
- **INSTALL `--install` exists but is NOT executed; requires explicit `UT18A_ALLOW_INSTALL=1`,`UT18A_CONSENT=I_UNDERSTAND_PROTECTED_AND_BACKUP`,`docs/00`,full backup,tested recovery,GPT+`C12A7328`,AVB,`boot sde49`,`userdata`...; `STOP` if any `fail`. Currently **NO-GO.**

## Capacity + target + dependency checks
`sweet`/`M2101K6G`; `product`; `orange`,`unlocked`,`AVB0`,`veritymode`; `docs/00`; payload sizes==;`sha256`;`ANDROID!`,v0,page4096,kaddr0x8000,ksize,padded;`C12A7328`,FAT32;`boot sde49`;`userdata`;`super`not;`metadata`not;`modem`not;`cache`not;`vbmeta`not;`abl/xbl`not;`dtbo`not;`recovery`not;`docs`; `CRC32`-GPT,backup;`first/last`,`num/es`,align; target partition `size`,`type`,`start`,`name`,`GUID`; `df`,`lsblk`,`/sys`,`/proc`,`parted print`,`ls`,`wc`,`stat`; capacity vs **626688+67108864+6442450944**+ESP overhead; `LABEL=UTROOT`,`TYPE=ext4`,unique,6GiB,`/sbin/init`,firmware,`rootfstype=ext4`,`rootwait`; `e2fsck -n`,`tune2fs`-read,`mkfs`/`mke2fs`-later-only; `unzip`,`sha256sum`,`tr`,`cat`,`getprop`,`fastboot`-read,`mknod`-no,`mkfs`-no; `unzip -p`,`fatls`,`ls`,`read`; OrangeFox `fox_sweet`,OFOX tools. **No `Native LP`,`HALIUM`.**

## STOP mechanism
`set -u`, no `set +e`, `STOP=1`, `fail`,`unk`; `STOP` if no permission;`docs/00`;`sweet`;`model`;`product`;no recovery;no backup;`sha256`;size;`ANDROID!`;AVB0;unlocked;GPT;`C12A7328`;`CRC`;`my/alt`;`num/es`;`first/last`;align;target;capacity;deps;`boot sde49`;`userdata`;ESP;`super`/protected;`mknod`;`mkfs`-to-hide;`Native LP`;INSTALL w/o consent. **STOP no write; `docs/RECOVERY.md`,`docs/BACKUP-STRATEGY.md`.**

## No big temporary extraction on internal HP
**CHECK ONLY reads inside ZIP; no full payload extracted.** Streaming extraction **`unzip -p ZIP payload/X | ...`** (or `unzip -p ... | sha256sum`, `| cmp`, `| target` later; NOT executed for target). No large `/tmp`; no `package_extract_dir` big copy in this design; no temp backup. **OrangeFox `package_extract_file` installer.sh small; payload streaming not proven runtime UNPROVEN.** No `fastboot fetch`.

## Recovery + protected
`docs/00`;`docs/RECOVERY.md`;`docs/BACKUP-STRATEGY.md`;MIUI14 sweet `V14.0.2.0.TKFIDXM`;`flash_all.bat`,not `flash_all_lock.sh`,not `.sh`,`crclist`,`sparsecrclist`,`gpt_*`,`rawprogram`,`patch`,`partition.xml`,`AVB0`,`images/*`;`fox_sweet`+Linux `fastboot`; no `flash_all_lock`; `boot sde49` backup; `recovery`,`dtbo`,`vbmeta*`,`abl/xbl*`,trust,`super`,`metadata`,`modem`,firmware,`userdata`,`cache`,`cust`,`misc`,`multiimg`,`imagefv`,`secdata`,`uefivarstore`,`keymaster`,`frp`,`persist`,...; GPT primary+backup; not `Native LP`.

## Tests executed (read-only, no partitions)
- `zip -9`. **`unzip -t UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`: no errors detected.**
- `zipinfo -l`. **`unzip -o ...` extract `installer.sh`,`payload-manifest.json`,`update-binary`,`updater-script` to `/tmp`; no payload big copy.**
- **Streaming full `unzip -p ZIP payload/ut-sweet-sweet-utroot.ext4 | sha256sum` == `7ae7fa5e…c0`, no temp.**
- **`e2fsck -n` UTROOT: clean.** `file/blkid` ext4 `LABEL=UTROOT`.
- **CHECK ONLY simulation `PKG_DIR=... sh installer.sh check-only`: `pass=17 fail=0 unproven=8 STOP=0 mode=check-only`, no device.** No `INSTALL`.
- shell syntax safe backticks removed (no `mkfs`/`mknod` executed). `MODE` fixed.
**NOT executed: INSTALL, `fastboot boot`,`fastboot flash`,`erase`,`GPT`,`mkfs`,`mknod`,`format`,`reboot`,flashing.**

## UNPROVEN
OFOX flashable end-to-end; `update-binary` arm32 on OFOX arm64; `updater-script` Edify args; `package_extract` streaming runtime; `unzip`/`sha256sum`/`mkfs`/`e2fsck` in OFOX; `C12A7328`/ESP target;`boot sde49`;GPT runtime;backup/restore;`userdata`/UTROOT target;capacity;AVB/ABL;`/sbin/init` inside 6GiB image;`LABEL=UTROOT` uniqueness on-device;`root=`,`/dev/console`,`switch_root`,`SYSTEMD`. `UNPROVEN`, not guessed. `docs/00`.

## Final
**PASS built+zip-tested+CHECK ONLY.** `UNPROVEN` runtime/flash. **NO-GO execute INSTALL.** No `mknod`,`mkfs`,GPT/flash/reboot,no commit/push,no pin/artifact change. Stopped.
