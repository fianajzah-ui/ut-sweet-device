# PROJECT-OVERVIEW

## Tujuan
Ubuntu Touch **native mainline** untuk **Xiaomi Redmi Note 10 Pro Global** (`sweet`, `M2101K6G`, Qualcomm **SM7150**, firmware MIUI14 Android13 `V14.0.2.0.TKFIDXM`), kernel **mainline v7.2**, **NO HALIUM**. Tujuan jangka panjang boot `ABL→Android boot.img→Kernel v7.2→Native UT Initramfs→…→UTROOT→switch_root→Ubuntu Touch`, rootfs `ext4`+`LABEL=UTROOT`.

## Prinsip
- **NO HALIUM**; no Android container wajib; `pmOS_root` kontrak lama; no `ubuntu.img`/microSD/loop/`userdata`-root/fallback; no microSD.
- **Read-only evidence**; klasifikasi `VERIFIED/PARTIAL/UNPROVEN/BLOCKED/NOT FOUND LOCALLY/NOT APPLICABLE`; test `PASS/FAIL/SKIP`.
- **Not yet proven runtime boot.** Not mengubah hasil audit jadi runtime PASS.

## Kernel & toolchain pins (tidak diubah)
`fd78d17954a86ea6ceb0c535e618ea129e09f8dd`,`7.1.0-sm7150+`,`c260b3af022f0a6e851bb6706574a82d4eaf482fec3b9277b4d91ca91c2f2527`,**LLVM 18.1.3**,`BOOT_*`,U-Boot `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`,`DEVICE_DTB=qcom/sm7150-xiaomi-sweet`,`UBUNTU_BASE_VERSION=24.04.3`,`ROOTFS_CHANNEL=24.04-2.x`. `docs/../configs/pins.env`.
