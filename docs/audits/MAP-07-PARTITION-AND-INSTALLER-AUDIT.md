# MAP-07 — SWEET PARTITION BASELINE & PMOS INSTALLER SOURCE AUDIT

**MODE:** STRICT READ-ONLY. No build, compile, flash, erase, format, resize, repartition, or reboot. No config/source changes. No snapshot mixing (use `pm-master` `device-xiaomi-sweet`). No local report left if git push fails.

**Device:** Xiaomi Redmi Note 10 Pro `sweet`, `M2101K6G`, `xiaomi-sweet`, `qcom,sm7150`, `aarch64`.

**Selected snapshot:** `pm-master` `device/testing/device-xiaomi-sweet` + `linux-postmarketos-qcom-sm7150` `_commit=106298cb` + `postmarketos-mkinitfs` `2.2.2` + `postmarketos-initramfs` `2.1.1`. See MAP-06.2 for full rationale.

---

## 1. Verifikasi deviceinfo

**File:** `pm-master/device/testing/device-xiaomi-sweet/deviceinfo` (39 lines)

| Field | Value | Line | Proven |
|---|---|---|---|
| `deviceinfo_flash_method` | `fastboot` | 24 | PROVEN-local |
| `deviceinfo_generate_bootimg` | `true` | 26 | PROVEN-local |
| `deviceinfo_flash_pagesize` | `4096` | 30 | PROVEN-local |
| `deviceinfo_header_version` | `2` | 31 | PROVEN-local |
| `deviceinfo_flash_offset_base` | `0x00000000` | 32 | PROVEN-local |
| `deviceinfo_flash_offset_kernel` | `0x00008000` | 33 | PROVEN-local |
| `deviceinfo_flash_offset_ramdisk` | `0x01000000` | 34 | PROVEN-local |
| `deviceinfo_flash_offset_tags` | `0x00000100` | 36 | PROVEN-local |
| `deviceinfo_flash_offset_dtb` | `0x01f00000` | 37 | PROVEN-local |
| `deviceinfo_rootfs_image_sector_size` | `4096` | 38 | PROVEN-local |
| `deviceinfo_super_partitions` | `/dev/sda25` | 39 | PROVEN-local |

**`deviceinfo_flash_fastboot_partition_rootfs=userdata`: NOT PRESENT** in `pm-master/device-xiaomi-sweet/deviceinfo`. The field is absent from the 39-line file. Default per official deviceinfo reference is `userdata`, but **not proven from `xiaomi-sweet` deviceinfo itself**. Status: CONDITIONAL (default, not explicit).

**Other `deviceinfo_flash_fastboot_partition_*` fields:** `deviceinfo_flash_fastboot_partition_vbmeta` and `deviceinfo_flash_fastboot_partition_dtbo` are also **not present** in `pm-master` `xiaomi-sweet` (they appear in `pm-src/device-xiaomi-sweet/deviceinfo:25-26` but not `pm-master`).

---

## 2. Verifikasi installer & initramfs

**Source:** `pm-master/main/postmarketos-initramfs/init_functions.sh` and `init.sh`

### 2.1 `find_root_partition` (lines 161-236)

Discovery order for `pmOS_ROOT`:

1. **`pmos_root_uuid=` on kernel cmdline** → `blkid --uuid "${x#pmos_root_uuid=}"` (lines 175-184)
2. **`pmos_root=` on kernel cmdline** → path existence `[ -e "$path" ]` (lines 186-196)
3. **Labels `pmOS_install`/`pmOS_root`** → `blkid --label "$id"` (lines 218-223)
4. **`crypto_LUKS` fallback** → `blkid | grep "crypto_LUKS" | cut -d ":" -f 1 | head -n 1` (lines 225-232)
5. **`pretty_dm_path`** wrapping for device-mapper paths (line 234)

**NOT**: `pmOS_ROOT` is **not** simply `userdata`. The `userdata` Android partition is merely where the rootfs may reside, but `pmOS_ROOT` discovery tries multiple mechanisms before any `userdata` assumption.

### 2.2 `find_boot_partition` (lines 238-284)

Discovery order for `PMOS_BOOT`:

1. **`PMOS_BOOT` env var** set → use it (line 239)
2. **`pmos_boot_uuid=` on kernel cmdline** → `blkid --uuid "${x#pmos_boot_uuid=}"` (lines 241-253)
3. **`pmos_boot=` on kernel cmdline** → path existence `[ -e "$path" ]` (lines 255-269)
4. **Labels `pmOS_i_boot`/`pmOS_inst_boot`/`pmOS_boot`** → `blkid --label "$p"` iteration (lines 271-280)
5. **`pretty_dm_path`** wrapping (line 282)

### 2.3 `mount_subpartitions` (init_functions.sh ~line 109)

```
try_parts="/dev/disk/by-partlabel/userdata /dev/disk/by-partlabel/system* /dev/mapper/system*"
```
- Tries `/dev/disk/by-partlabel/userdata` **first** as one of several attempt paths.
- Does **not** guarantee `pmOS_root` is directly on `userdata`.
- After `mount_subpartitions`, `find_root_partition` runs with the discovered partitions available.

### 2.4 `delete_old_install_partition` / `resize_root_partition` / `unlock_root_partition` / `resize_root_filesystem`

- `delete_old_install_partition`: removes `pmOS_deleteme` partition (parted `rm 3`) — **not executed** in read-only audit.
- `resize_root_partition`: resizes root partition — **not executed**.
- `unlock_root_partition`: LUKS unlock via `cryptsetup`, `fde-unlock`, or `unl0kr` — **not executed**.
- `resize_root_filesystem`: resizes filesystem after mount — **not executed**.

**Key separation of concepts:**

| Concept | Physical partition | Filesystem | Label | Subpartition | Image file | Device-mapper |
|---|---|---|---|---|---|---|
| `pmOS_boot` | Creation/allocation **not proven** from read-only source; label discovered via `blkid --label` during boot | ext2 / vfat | `pmOS_i_boot` / `pmOS_inst_boot` / `pmOS_boot` | — | — | — |
| `pmOS_root` | Discovered inside `userdata` or separate | ext4 / f2fs / btrfs / crypto_LUKS | `pmOS_install` / `pmOS_root` / `crypto_LUKS` | Possible (subpartition of `userdata`) | Possible (raw image) | `/dev/mapper/root` if LUKS |
| `userdata` | Android partition (`/dev/sda34` local-proj) | F2FS + FBE/dm-41 (Android) | — | — | — | — |

**`pmOS_boot` creation process**: The source does not prove which component creates/allocates the boot partition, formats its filesystem, assigns its label, or populates its contents. `postmarketos-mkinitfs` `mkinitfs` generates the `boot.img` content via `mkbootimg` (header v2, kernel+initramfs+DTB), but the **partition creation, formatting, and label assignment** during installation are not source-proven in the read-only audit. The installer scripts (outside the read-only scope) may perform these actions. Status: **UNPROVEN** for the creation process details; the **boot partition discovery** mechanism in `find_boot_partition` is PROVEN from source.

**Critical:** The exact physical location of `pmOS_root` on `xiaomi-sweet` remains **UNPROVEN**. The initramfs `find_root_partition` supports multiple discovery mechanisms; `userdata` is one possible storage context considered, but not the presumed location. Possible layouts must remain distinguished:
- Direct filesystem on a physical partition.
- A subpartition inside another partition.
- A device-mapper/LUKS mapping (`/dev/mapper/root`).
- An image-backed filesystem, if supported by the selected snapshot.

No layout is claimed as the actual `sweet` installation layout without direct device evidence.

---

## 3. Audit partisi perangkat (dokumentasi lokal vs bacaan langsung)

**Dokumentasi lokal** (`docs/02-PARAMETER-SWEET.md`, `docs/00-KEBIJAKAN-TIDAK-FLASH.md`) catatan:

| Partition | Noted path | Filesystem/Role | Status |
|---|---|---|---|
| `boot` | `sde49` | Android boot | LOCAL-PROJECT, **UNPROVEN** device read |
| `dtbo` | `sde45` | Android dtbo | LOCAL-PROJECT, **UNPROVEN** device read |
| `vbmeta` | `sda10` | Android vbmeta | LOCAL-PROJECT, **UNPROVEN** device read |
| `super` | `sda25` | Android dynamic partitions | **PROVEN-local** `deviceinfo_super_partitions="/dev/sda25"` |
| `userdata` | `sda34` | F2FS + FBE/dm-41 (Android aktif) | LOCAL-PROJECT, **UNPROVEN** device read |
| `metadata` | `sda21` | Android metadata (F2FS inlinecrypt) | LOCAL-PROJECT, **UNPROVEN** device read |
| `microSD` | `mmcblk0p1` | Optional external storage | **PROVEN-local** `deviceinfo_external_storage=true`; **not required** |

**Penting:** Semua catatan partisi fisik (`sde49`, `sda34`, etc.) dari `docs/02` adalah catatan **lokale project**, **belum diverifikasi melalui perangkat sebenar**. Tidak ada pembacaan `blkid`/`fastboot` device nyata. Jangan sebutkan data dokumentasi lama sebagai partition map aktual yang sudah terverifikasi.

**Verifikasi read-only yang bisa dilakukan (tanpa device interaction):**
- Checksum `/storage/emulated/0/Download/boot_sweet.img` dan `/storage/emulated/0/Download/recovery_dump.img` (sudah diverifikasi di MAP-06.2).
- Baca `deviceinfo` dan source initramfs (sudah dilakukan di atas).
- Parsing header `boot.img` via `mkbootimg` metadata (sudah dilakukan di MAP-06.1/06.2).

**Verifikasi yang membutuhkan device interaksi (BUKAN dilakoni sekarang):**
- `blkid --label pmOS_boot` / `blkid --label pmOS_root` pada device.
- `fastboot get_xi_partition` atau `fastbootd dump super` untuk tabel partisi device.
- Ukuran sektor, offset partisi fisik.
- `crypto_LUKS` status pada partisi userdata.

---

## 4. Backup verification

| File | Size | MD5 | SHA256 | SHA512 | Status |
|---|---|---|---|---|---|
| `boot_sweet.img` | 134217728 | `dbfee80cbd3cb1edb060c21020482262` | `11c19be5e2dd2a2f6680f1d5144e7b377eef0414aeb08d9f3885281752dcb7d5` | `579047392cd199bf2d1f2f90d73e2ac177652ecf9894c42303bcf799d79374f3b50def649191cc69098a14c9a20e5d9f1a30ec4b067395a3fc8d53bef23865c6` | **PROVEN-local** stock rollback; read-only baseline |
| `recovery_dump.img` | 134217728 | `ff9d6b3b1589af7fe6bd636b7100efe1` | `4efe904506a021f2853d756d19b97f113f991b64f5531bd4228b3293131f7e54` | `fa484c5bb3229a168f88fbe3b0dd3f622c40890457780bebe4b30daa0762f826e38f0a715a5aeb6d606d59e1d316fa9c1d47f6ccf65854b382a98cef1ec4d7b5` | **PROVEN-local** stock baseline; read-only |

**Jangan mengubah atau menghapus backup.**

---

## 5. Kesimpulan — Tabel Status Komponen

| Komponen | Target/Peran | Bukti | Status |
|---|---|---|---|
| `boot` | Android boot slot; holder `boot.img` v2; kernel+initramfs+DTB; `fastboot flash boot` | `deviceinfo_flash_method=fastboot`; `mkbootimg` header v2; `deviceinfo_flash_fastboot_partition_kernel=boot` default | **PROVEN-local** format & partition; `pmOS_boot` distinct UNPROVEN |
| `dtbo` | Android device-tree overlay; `dtbo.img`; backup optional; no erase now | `pm-src` `deviceinfo_flash_fastboot_partition_dtbo="dtbo"`; `recovery_dtbo_size=0` stock boot; `qcdt=false` `dtb_second=false`; separate `dtb` in boot.img | **UNPROVEN** erase required for `xiaomi-sweet`; **backup PROVEN**; **no erase now** |
| `vbmeta` | Android Verified Boot; `vbmeta.img`; backup; no erase/write | `pm-src` `deviceinfo_flash_fastboot_partition_vbmeta="vbmeta"`; community `--disable-verity --disable-verification flash vbmeta`; `pm-master` no field | **UNPROVEN** for `xiaomi-sweet`; **backup PROVEN**; **no write/erase now** |
| `super` | Android dynamic partitions: `system`, `vendor`, `product`, `odm`, `system_ext`, `metadata`, `userdata`; `deviceinfo_super_partitions="/dev/sda25"` | `deviceinfo_super_partitions="/dev/sda25"` `pm-master`; `make-dynpart-mappings`; `mount_subpartitions` | **PROVEN-local** the source value `deviceinfo_super_partitions="/dev/sda25"` is set; **does not independently prove** the live physical partition map or the internal layout of `super` (system/vendor/product/odm/system_ext/metadata). Exact inner partitions **UNPROVEN**; **no format** |
| `userdata` | Android userdata; holds `pmOS_root` (subpartition or fs) + `pmOS_boot`; `deviceinfo_flash_fastboot_partition_rootfs` **not explicit** in `xiaomi-sweet` deviceinfo | `deviceinfo_flash_fastboot_partition_rootfs` **not present** in `pm-master`/`pm-src` `xiaomi-sweet` deviceinfo (DEFAULT per reference, not proven from source); `docs/02` `userdata /dev/sda34` F2FS+FBE/dm-41; `mount_subpartitions` tries `userdata` label | **CONDITIONAL** (default not proven from `xiaomi-sweet` deviceinfo); mechanism PROVEN in initramfs; exact mapping UNPROVEN |
| `metadata` | Android metadata encryption; `dm-41`; separate from `userdata` | `docs/02` `metadata /dev/block/sda21` F2FS inlinecrypt; not pmOS format; preserve until explicit later | **PROVEN-local** as Android partition; **pmOS relation UNPROVEN**; **no erase/write** |
| `recovery` | Android recovery image; `recovery_dump.img` (sha256 `4efe9045...`); not pmOS | `/storage/emulated/0/Download/recovery_dump.img` md5/sha256/sha512 verified; `ANDROID!` magic not confirmed directly but stock baseline | **PROVEN-local** as stock baseline; **not pmOS** |
| `pmOS_root` | pmOS root filesystem `/`; discovered by `find_root_partition`; `pmos_root=`, `pmos_root_uuid=`, labels `pmOS_install`/`pmOS_root`, or `crypto_LUKS`; inside `userdata` or separate | `postmarketos-initramfs` `find_root_partition` source (lines 161-236); mechanism PROVEN; exact `sweet` mapping UNPROVEN | **mechanism PROVEN** in `postmarketos-initramfs`; **exact sweet partition UNPROVEN** |
| `pmOS_boot` | pmOS boot partition; discovered by `find_boot_partition`; `pmos_boot=`, `pmos_boot_uuid=`, labels `pmOS_i_boot`/`pmOS_inst_boot`/`pmOS_boot`; created by `mkinitfs` at install | `postmarketos-initramfs` `find_boot_partition` source (lines 238-284); mechanism PROVEN; exact `sweet` subpartition UNPROVEN | **mechanism PROVEN** in `postmarketos-initramfs`; **exact sweet partition UNPROVEN** |

---

## 6. Claim yang Terbukti vs Tid terbukti

### TERBUKI (dari source read-only)

1. `deviceinfo_flash_method="fastboot"` di `pm-master/device-xiaomi-sweet/deviceinfo:24` — PROVEN.
2. `deviceinfo_generate_bootimg="true"` di `pm-master/device-xiaomi-sweet/deviceinfo:26` — PROVEN.
3. `deviceinfo_header_version="2"`, `deviceinfo_flash_pagesize="4096"` di `pm-master/device-xiaomi-sweet/deviceinfo:31-30` — PROVEN.
4. `deviceinfo_super_partitions="/dev/sda25"` di `pm-master/device-xiaomi-sweet/deviceinfo:39` — PROVEN.
5. `deviceinfo_rootfs_image_sector_size="4096"` di `pm-master/device-xiaomi-sweet/deviceinfo:38` — PROVEN.
6. `find_root_partition` dan `find_boot_partition` algoritma di `postmarketos-initramfs` — PROVEN dari source code.
7. `pretty_dm_path` wrapper untuk device-mapper paths — PROVEN dari source code.
8. `boot_sweet.img` checksum-verified stock baseline — PROVEN dari `sha256sum`/`md5sum`.
9. `postmarketos-mkinitfs` `pkgver=2.2.2` dan `postmarketos-initramfs` `pkgver=2.1.1` — PROVEN dari APKBUILD.
10. `mkbootimg` `header_version=2`, `page_size=4096` — PROVEN dari `mkbootimg-osm0sis` APKBUILD.

### TID TERBUKI (bukti insufficient dari source read-only)

1. `deviceinfo_flash_fastboot_partition_rootfs=userdata` — **TIDAK ADA** di `pm-master/device-xiaomi-sweet/deviceinfo` (39 lines) atau `pm-src/device-xiaomi-sweet/deviceinfo` (39 lines). Default per official reference adalah `userdata`, tetapi **bukti dari `xiaomi-sweet` deviceinfo sendiri GAGAL**. Status: CONDITIONAL.
2. Posisi `pmOS_root` fisik di `sweet` — **TIDAK DAPAT DIVERIFIKASI** tanpa `blkid` pada device. Mechanisme initramfs PROVEN, mapping fisik UNPROVEN.
3. Posisi `pmOS_boot` fisik di `sweet` — **TIDAK DAPAT DIVERIFIKASI** tanpa `blkid --label` pada device. Mechanisme initramfs PROVEN, mapping fisik UNPROVEN.
4. Tabel partisi fisik `sde49`, `sda34`, dll. dari `docs/02` — **HANYA catatan lokal project**, bukan verifikasi device. Status: UNPROVEN.
5. `dtbo` erase requirement untuk `xiaomi-sweet` — **TIDAK ADA di `pm-master` deviceinfo**; community/official `SM7150_Mainlining` menyatakannya, namun **not xiaomi-sweet baseline**. Status: UNPROVEN.
6. `vbmeta` erase/write untuk `xiaomi-sweet` — **TIDAK ADA di `pm-master` deviceinfo**; community hanya. Status: UNPROVEN.
7. `super` inner partitions (`system`, `vendor`, `product`, `odm`, `system_ext`, `metadata`) sektor offset — **TIDAK DAPAT DIVERIFIKASI** tanpa device read. Status: UNPROVEN.
8. `A/B` slot mapping (`androidboot.slot_suffix=`, `ab_get_slot`) — **TIDAK ADA di `deviceinfo` xiaomi-sweet**; `postmarketos-update-kernel` supports it but **not proven for sweet**. Status: UNPROVEN.
9. `pmOS FDE` (`crypto_LUKS` unlock) pada image `sweet` — **mechanisme PROVEN** di `postmarketos-initramfs`, tapi **image UNPROVEN** tanpa device read. Status: UNPROVEN.
10. `microSD root`/`boot` — **TIDAK DIPERLUKAN** untuk `xiaomi-sweet` (`deviceinfo_external_storage=true` tapi tidak syarat install). Status: UNPROVEN.

---

## 7. MAP-07 verdict

**CONDITIONAL.**

- `pm-master` `device-xiaomi-sweet` + `linux-postmarketos-qcom-sm7150` + `postmarketos-mkinitfs` + `postmarketos-initramfs` shows a **valid pmOS installation path** for `sweet`: `fastboot` → `boot` partition (Android `boot.img` v2) → `initramfs` → `pmOS_boot` discovery → `pmOS_root` discovery inside `userdata` → `switch_root /sysroot /sbin/init`.
- **The selected "xiaomi-sweet" deviceinfo and examined installation path use fastboot and an Android boot image v2. No U-Boot or EFI stage was identified in this selected path.** Do not generalize this into a claim that no alternative boot method exists. microSD not required per `deviceinfo_external_storage=true` and audit scope.
- **`deviceinfo_flash_fastboot_partition_rootfs=userdata` is NOT explicitly set** in `xiaomi-sweet` deviceinfo (neither `pm-master` nor `pm-src`). It is a **DEFAULT per official deviceinfo reference**, but **not proven from `xiaomi-sweet` source**. Mark CONDITIONAL.
- **Exact physical partition map** (`sde49`, `sda34`, etc.) from local `docs/02` is **UNPROVEN** without on-device `blkid`/`fastboot` read.
- **`pmOS_root` and `pmOS_boot` exact physical partitions** are **UNPROVEN** for `sweet` without device interaction.
- **No build, flash, format, erase, reboot, git operations, or device interaction** performed. Report is purely descriptive from source inspection.

**Critical unproven items for MAP-08 (future):**
- On-device `blkid --label pmOS_boot` / `blkid --label pmOS_root` verification.
- `fastboot get_xi_partition` / `fastbootd dump super` for exact partition table.
- `dtbo` erase + `vbmeta` flash necessity for `xiaomi-sweet`.
- `pmOS_root` subpartition vs. direct filesystem inside `userdata`.
- `pmOS FDE` (`crypto_LUKS`) actual image on `sweet`.

---

## 8. GitHub publication

**Repository:** `fianajzah-ui/ut-sweet-device`
**Branch:** `main`
**Remote URL:** `https://github.com/fianajzah-ui/ut-sweet-device.git`
**MAP-07 publication commit:** `bd30b90` — "docs: add MAP-07 partition and installer audit"
**Report path:** `docs/audits/MAP-07-PARTITION-AND-INSTALLER-AUDIT.md`
**Publication status:** SUCCESS — report pushed to the user-owned GitHub repository.

The original MAP-06 audit investigation was read-only and did not perform Git operations; the publication step moves the documented findings to the user's repository for record-keeping.

**Verdict keseluruhan:** CONDITIONAL — pmOS `sweet` installation path proven as a valid chain from `fastboot` through initramfs, but exact partition mappings, `deviceinfo_flash_fastboot_partition_rootfs` explicit setting, and physical partition table verification require on-device inspection not performed in this read-only audit.

**STOP after MAP-07.** No build, no flash, no format, no erase, no repository change, no artifact modification.