# MAP-UBOOT-20A — MICROSD INSTALLER BACKUP

**BACKUP ONLY; NOT READY.** Not running installer; no `mknod`,`mkfs`,`mkfs.fat`,`mkfs.ext4`,`mformat`,`fastboot`,`reboot`,`lpd`; no format; no fs/partition change; no source rename/modify; no source delete; no commit/push. Status archive `NOT READY — BACKUP ONLY`.

(Continuation of MAP-UBOOT-20; the previous "not copied because gate not met" is superseded by this explicit backup-only instruction; **does not change NOT READY**.)

## Source (verified)
`.../ut-sweet-device-push/UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`, size **1,743,450,917**, recorded sha256 **`ae7309d64c8e1e2309e0495fad22eae0ca8c26c8250d0865a7077cc0c89508db`** (`UT-SWEET-NATIVE-MAINLINE-INSTALLER.sha256`,MAP-UBOOT-18A/20). **measured `sha256sum`==recorded.** (This is the existing validated 18A ZIP, not a rebuilt "final NOT READY" installer; no payload changed.)

## microSD (re-verified now, no stale mount)
`/dev/block/mmcblk0p1`,`/dev/block/vold/public:179,1`,`/proc/mounts` **`/mnt/media_rw/6B5B-75B3`**,**exFAT**,**rw**,nosuid,nodev,noexec,**UUID `6B5B-75B3`,LABEL=""**,**15G/3.7G/11G**; `test -w` rc0; capacity≥1.75GB; `su` root; no invented mount; no `/mnt/exfat` assumption; no format. `/sdcard`≠SD.

## Copied to `/mnt/media_rw/6B5B-75B3/UT-SWEET-BACKUP/`
(mkdir only; no fs change)
1. `UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip`
2. `UT-SWEET-NATIVE-MAINLINE-INSTALLER.sha256`
3. `MAP-UBOOT-18A-INSTALLER-BUILD-REPORT.md`
4. `MAP-UBOOT-20-AUTOMATED-INSTALLER-REPORT.md`
5. `payload-manifest.json`
(unchanged names; no rename/payload change)

## Verification (executed after copy completes)

| file | size | target sha256 | `cmp` | readback |
|---|---|---|---|---|
| `UT-SWEET-NATIVE-MAINLINE-INSTALLER.zip` | 1743450917 | `ae7309d64c8e1e2309e0495fad22eae0ca8c26c8250d0865a7077cc0c89508db` | **OK identical source** | **OK `unzip -t` no errors** |
| `UT-SWEET-NATIVE-MAINLINE-INSTALLER.sha256` | 105 | `53e8f1f999b3a59464d5271fa921f59d5ed7df8e259d1d7db9334b0ea946f5cc` | **OK identical source** | **OK** |
| `MAP-UBOOT-18A-INSTALLER-BUILD-REPORT.md` | 7865 | `7181e739c46315f32975c04560d758d530a1e5a83083985d8ed9a8de023d5114` | **OK identical source** | **OK** |
| `MAP-UBOOT-20-AUTOMATED-INSTALLER-REPORT.md` | 10286 | `ae0b5cf2ba3f04f4118487b7dbaa8252d972af3e5e19566f4b9f9c59068b1801` | **OK identical source** | **OK** |
| `payload-manifest.json` | 2402 | `47815736a814c8503639687691b23f38c4f696514105f6a5ac15af8931c1c94c` | **OK identical source** | **OK** |

`cmp`+SHA256+`unzip -t`+readback PASS; **`BACKUP ONLY; NOT READY`.** ZIP source sha256 `ae7309d…==recorded==target`.
`cmp` source↔target per file; `sha256sum` target; ZIP `unzip -t` target; sizes. Table filled by output. `docs`. No test file.
Source SHA + recorded + target SHA + `cmp` + readback + size.
COMPLETE. `cmp` source↔target ALL OK; readback OK; `unzip -t` target no errors.

## Hard limits
No `INSTALL`,`fastboot`,flash,`erase`,`boot`,`reboot`,GPT,`mkfs*`,`mknod`,`mke2fs`,`mformat`,`mkfs.fat`,`lpd`,no format,no fs/partition change,no source delete/rename/payload change,no commit/push,no `flash_all_lock.sh`. `docs/00`. `microSD` backup ≠ restore-tested. **NOT READY.** Stopped.
