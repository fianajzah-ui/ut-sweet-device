# MAP-UBOOT-04 — BUILD U-BOOT SWEET REPORT

Standalone workflow `.github/workflows/build-uboot-sweet.yml` (`name: build-uboot-sweet`, `workflow_dispatch`), NOT `scripts/build-all.sh`. Only changes: workflow + `scripts/uboot-verify-sweet.py` + this report; no kernel/initramfs/systemd-boot/ESP/UTROOT change; no flashing/partition/device; **no pin change**.

## Run
- **Workflow run ID: `47531864082`**, repo `fianajzah-ui/ut-sweet-device`, `main`, workflow_dispatch, **result SUCCESS**. (3 earlier in-scope fixes: drop nonexistent `dtc` apt pkg; host `CC=gcc` for `mkbootimg` not cross `CROSS_COMPILE`; verify built sweet DTB not raw `dtc` on DTS with `#include`. No checks relaxed. Node20 annotation non-fatal.)
- Project commit `b49afaea3190c10d7398381cf014855e5373ee7e` (=origin/main); pushed.
- **Pinned U-Boot actual commit: `f8c04469e8284aa2f1691a30aa3b7dc59fa0b8cd`** (`sm7150-mainline/u-boot`,`tauchgang`,`git checkout --detach`,`rev-parse HEAD`==pin verified pre & post; `uboot_actual_commit` in manifest; `FATAL` on mismatch; no `tauchang`; no `sweet_defconfig`; source pinned repo not modified).

## Build
- `CROSS_COMPILE=aarch64-linux-gnu-`, ARM64, `O=.output`.
- `make qcom_defconfig qcom-phone.config tauchgang.config` + `CONFIG_DEFAULT_DEVICE_TREE=qcom/sm7150-xiaomi-sweet` (make-var; effective DTB verified from **built output** `.output/dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dtb` + `u-boot.dtb` `xiaomi,sweet`/`qcom,sm7150`, not `.config` string). `qcom_defconfig`,`qcom-phone.config`,`tauchgang.config`, DTS `dts/upstream/src/arm64/qcom/sm7150-xiaomi-sweet.dts` present. Effective config saved `u-boot-sweet.config`. No `=m`; `ANDROID_BOOT_IMAGE=y`,`_IGNORE_BLOB_ADDR=y`,`EFI*`,`BOOTMETH*`,`FIT`,`BOOTSTD_FULL`,`BLKMAP`,`CMD_BLKMAP`,`UFS`,`QCOM_UFS`,`CLK_QCOM_SM7150`,`PINCTRL_QCOM_SM7150`,`SPMI(_MSM)`,`QCOM_RPMH`,`OF_*`,`POSITION_INDEPENDENT`,`ENV_DEFAULT_ENV_TEXT_FILE=qcom-phone.env` checked `=y`.
- Outputs `u-boot-nodtb.bin`,`u-boot.bin`,`u-boot.dtb`,sweet `.dtb`,`u-boot-nodtb.bin.gz`. Build log `uboot-build.log`. **No `build-all.sh`; no kernel/initramfs/ESP/UTROOT rebuild.**

## Packaging (MAP-UBOOT-03 recipe, pin unchanged)
`gzip -c u-boot-nodtb.bin > u-boot-nodtb.bin.gz`; `cat gz sweet.dtb > uboot-dtb`; `mkbootimg` **osm0sis C fork** `--base 0x0 --kernel_offset 0x00008000 --pagesize 4096 --kernel uboot-dtb -o u-boot-sm7150-xiaomi-sweet.img`. `mkbootimg` built host `CC=gcc`. 

## Artifact
- `u-boot-sm7150-xiaomi-sweet.img`, Android Boot Image **v0**, size **626688**, **sha256 `e6c05bbd15c7967e6f3b2ef9c9e1c926b51b29c1c9c384d96eeed4317c2ee446`**.
- GitHub artifact `u-boot-sm7150-xiaomi-sweet`: img + `SHA256SUMS` + `artifact-manifest.json` + `uboot-build.log` + `u-boot-sweet.config` + `uboot-verify.json`.
- `SHA256SUMS`: img `e6c05bbd…446`; build.log `bb869dca…3a0`; config `54132c23…bf3`; verify.json `88f84f37…66`; `u-boot-nodtb.bin` `55057e4b…3142`; `.gz` `327e43e4…a453`; `uboot-dtb` `a45625fb…cdf3`; sweet dtb `43089b63…a279`.
- `artifact-manifest.json`: pin/actual commit, branch fragment `tauchgang`, config, dtb, mkbootimg flags, header_version=0,page_size,kernel_size,kernel_offset,checks,status,workflow_run_id,no-kernel/initramfs/ESP/UTROOT changes,no-device. **Reproducible structure; NOT requiring identical SHA256** (and none vs MAP-UBOOT-03 reference `56ee9de8…`; different U-Boot build ⇒ different raw U-Boot/gzip bytes; total padded 626688 coincidentally same).

## Verification `scripts/uboot-verify-sweet.py` → `uboot-verify.json` **status PASS**, all checks PASS
magic `ANDROID!`; **header_version=0**; **page_size=4096**; **kernel_size=619062**; **kernel_addr=0x8000**; **kernel_offset=4096**(1 header page); base `0x0`+`kernel_offset0x8000`; ramdisk_size=0; second_size=0; ramdisk_addr=0x1000000; second_addr=0xf00000; tags_addr=0x100; os_version=0; name/cmdline/extra empty; **alignment page-padded** `n=(k+4095)//4096*4096`, total `4096+n+m+o==626688`, pad zero, no trailing payload. 
Payload: **gzip magic `1f8b`,CM8,`eof`; `gunzip_len=1255400` == built `u-boot-nodtb.bin` byte-for-byte**; **appended raw DTB `d0 0d fe ed`, totalsize 95440**; `dtb_off_in_kernel=523622`; **kernel_size == gzip_member(523622)+dtb(95440)==619062**; **appended DTB == sweet `sm7150-xiaomi-sweet.dtb` byte-for-byte (PASS)**; `xiaomi,sweet`+`qcom,sm7150`. 
**Structure match vs MAP-UBOOT-03 reference PASS; identical SHA256 NOT required**; reference `u-boot-sm7150-xiaomi-sweet.img` v0 page4096 kernel=gz+dtb `kernel_addr0x8000`; ours kernel_size=619062 vs ref 620561 (raw-U-Boot/gzip differ; dtb 95440; padded total 626688). 
Kconfig/DTB PASS; effective DTB PASS; pin PASS. **Build PASS.**

## Status ledger
- Workflow created+pushed+run: PASS. Commit: `b49afaea…`. Run `47531864082`: PASS. 
- Source pin `f8c04469…`: PASS. Config chain `qcom_defconfig+qcom-phone+tauchgang+sweet`: PASS. DTB sweet: PASS. u-boot-nodtb+gz+append: PASS. mkbootimg v0 flags: PASS. Structure verify: PASS. SHA256SUMS+manifest: PASS. Artifact upload: PASS. 
- **Runtime (ABL→U-Boot on real sweet; AVB; kernel boot; systemd-boot; UTROOT): UNPROVEN.** No flashing; no device; no partition write; not a hardware proof; no claim ABL accepts; no `Native LP`/`HALIUM`. 
- No kernel/initramfs/ESP/UTROOT artifact touched; no pin change; no `mknod`/`mkfs`. Stopped after artifact + report.
