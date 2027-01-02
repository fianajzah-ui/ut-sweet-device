# Camera bringup notes (Xiaomi Redmi Note 10 Pro / sweet, sm7150)

## Device / kernel
- Device: Xiaomi Redmi Note 10 Pro (`xiaomi-sweet`, SM7150)
- Running kernel: `7.1.0-sm7150+` (aarch64)
- Kernel build used (from `ut-sweet-kernel-v7.2-52469962526.zip` manifest):
  - repo: `aleks-spv/linux`
  - branch: `v7.2`
  - commit: `f948f7223047ab319b97b67c9b510a35fc3175ac`
- Boot: EFI (`vmlinuz.efi` + DTB), installed to cache partition (`/dev/sda31`, vfat) with `dtbs/qcom/sm7150-xiaomi-sweet.dtb`.

## Current symptom
Plasma Camera / libcamera cannot find any camera.

libcamera log:
- `libcamera v0.7.0`
- `SimplePipeline simple.cpp:1899 No sensor found for /dev/media0`
- `Failed to find any cameras`

(After installing `libcamera-ipa` the previous "No IPA found" warning disappears, but the sensor is still not found.)

## What is present
`/dev/media0` exists and is the Qualcomm CAMSS device:

- `media-ctl -p -d /dev/media0` shows only internal CAMSS entities:
  - `msm_csiphy0..3`, `msm_csid0..`, `msm_vfe*` / isp blocks
- **No camera sensor subdevice entities** appear in the media graph.

So CAMSS is probed, but no sensor is exposed.

## Root cause (kernel side)
Kernel journal shows the IMX355 DT node is present and the driver probes, but fails to read/identify the sensor:

- `/soc@0/cci@ac4b000/i2c-bus@0/camera@1a: Fixed dependency cycle(s) with /soc@0/camss@ace0000`
- `platform ace0000.camss: Adding to iommu group 9`
- `imx355 14-001a: failed to find sensor: -5`
- `imx355 14-001a: probe with driver imx355 failed with error -5`

`-5` is `-EIO` (I2C read/ID failure). Because probe fails, the sensor never registers as a V4L2 subdev, so libcamera has no camera to enumerate.

## DT observation (from kernel zip DTS)
The kernel DT (`artifacts/sweet-dtb.dts`) contains:

- `cci@ac4b000` (qcom,sm7150-cci), status ok
- `camera@1a` on `i2c-bus@0`:
  - `compatible = "sony,imx355"`
  - `reg = <0x1a>`
  - `reset-gpios`, `clocks`, `avdd/dvdd/dovdd-supply`
  - CSI-2 endpoint (4 lanes) linked to camss (`remote-endpoint = <0xa4>`)
- `camss@ace0000` (qcom,sm7150-camss)

So the sensor node exists, but the hardware does not answer as expected during probe.

## Sweet camera sensors (vendor reference)
From `vendor.img` (`/vendor/lib64/camera/`) this sweet unit exposes sensor modules for:
- `imx355` (ultrawide, sunny/ofilm)
- `imx471` (front, sunny/ofilm)
- `ov5675` (macro, sunny/ofilm)
- `s5kgw3` / `s5khm2` (wide/main, sunny/ofilm)
- `gc02m1` / `ov02b1b` (depth, sunny/ofilm)

This confirms `imx355` is a valid sweet sensor (ultrawide), but sweet has multiple sensor variants per role.

## Why this happens (likely)
Common causes for `imx355 ... failed to find sensor: -5` on this bringup:
- Wrong sensor variant/address for this exact unit (sweet ships different sensor variants).
- Power/clock/reset sequence mismatch for this board (regulators, reset GPIO polarity/timing, MCLK rate).
- DT wiring/link issue for the selected sensor endpoint.
- Sensor driver expectations not matching this module.

## Practical next steps
1. **Confirm the exact sensor for this unit/role** from Xiaomi sweet Android kernel DT (MIUI GPL / LineageOS sweet kernel DT) and compare CCI bus, I2C address, regulators, reset GPIO, clocks, CSI lanes.
2. **Compare/fix the mainline DT node** for `imx355@1a` against the known-good sweet camera DT.
3. **Rebuild kernel + DTB** from the same source base (`aleks-spv/linux`, v7.2 / matching commit), install to cache partition (`vmlinuz.efi` + `dtbs/qcom/sm7150-xiaomi-sweet.dtb` + modules), reboot.
4. **Verify**:
   - `dmesg | grep -i imx355`
   - `media-ctl -p -d /dev/media0` (sensor entity should appear)
   - open Plasma Camera / libcamera
5. If still `-5`, debug I2C/power: confirm which sensor is physically present, check reset/power rails, and try enabling the correct sensor node for this variant.

## Useful references
- sm7150-mainline kernel: https://github.com/sm7150-mainline/linux
- postmarketOS sweet page (boot image goes to `cache` partition): https://wiki.postmarketos.org/wiki/Xiaomi_Redmi_Note_10_Pro_(xiaomi-sweet)
- sm7150 mainline camera bringup guide: https://github.com/trycarlos/carlos/blob/main/skills/carlos/references/guides/mainline-camera.md
- LineageOS sweet device tree (sensor blob list): https://github.com/LineageOS/android_device_xiaomi_sweet

## Notes
- Reinstalling the existing `ut-sweet-kernel-v7.2-52469962526.zip` kernel was verified as a no-op (same `vmlinuz.efi` and same `sm7150-xiaomi-sweet.dtb` SHA256 already installed). The camera issue is not caused by a wrong kernel install.

## Local findings (this device)

### Vendor sensors (from MIUI `vendor.img`)
`/vendor/lib64/camera/` confirms this sweet has modules for:
- `imx355` ultrawide (sunny/ofilm)
- `imx471` front (sunny/ofilm)
- `ov5675` macro (sunny/ofilm)
- `s5kgw3` / `s5khm2` wide/main (sunny/ofilm)
- `gc02m1` / `ov02b1b` depth (sunny/ofilm)

So the IMX355 node is plausible for this device (ultrawide role).

### DT node (from installed kernel DTB)
Decompiled `sm7150-xiaomi-sweet.dtb` (from the installed v7.2 zip) shows:
- `cci@ac4b000` enabled
- `camera@1a` (`sony,imx355`, reg `0x1a`) on `i2c-bus@0`
- reset: tlmm GPIO 25, active-low
- mclk: CAM MCLK on gpio14, 19.2MHz (`0x124f800`)
- supplies: avdd 2.8V (always-on), dvdd 1.2V (always-on), dovdd 1.8V (gpio-controlled)
- 4-lane CSI endpoint linked to camss

### Why it still fails
Probe fails at chip-ID read (`failed to find sensor: -5` = I2C EIO), so the issue is likely one of:
- wrong power/reset sequencing for this exact sweet variant/module
- wrong rail/GPIO/clock details
- sensor variant mismatch on this unit
- CCI/sensor power rail not actually reaching the sensor as expected

### Immediate next debug steps
1. Compare this node against Xiaomi sweet Android kernel camera DTS (MIUI GPL / LineageOS sweet kernel DT) for the same sensor (imx355 ultra).
2. Verify regulator/reset/clock against vendor config.
3. Rebuild kernel with DT fix via CI, flash `vmlinuz.efi` + `sm7150-xiaomi-sweet.dtb` (+ modules if needed) to cache partition.
4. Re-test:
   - `sudo journalctl -k -b | grep -i imx355`
   - `media-ctl -p -d /dev/media0`

## Proposed test patch (supply mapping)

Mainline IMX355 binding requires `avdd-supply`, `dvdd-supply`, `dovdd-supply`.
Downstream sweet ultra only uses VIO (1.8V, pm6150l gpio 4 = `camera_uw_dovdd`).

**Test patch (safe for binding):** point avdd/dvdd to the same known-good VIO rail.

```dts
/* camera@1a (sony,imx355), ultra, CCI0 bus 0 */
avdd-supply  = <&camera_uw_dovdd>; /* test: was fixed 2.8V always-on */
dvdd-supply  = <&camera_uw_dovdd>; /* test: was fixed 1.2V always-on */
dovdd-supply = <&camera_uw_dovdd>; /* keep: 1.8V gpio-controlled (pm6150l gpio4) */
```

Do **not** remove avdd/dvdd properties (driver/binding requires them).

Build + flash + verify:
```sh
sudo journalctl -k -b | grep -i imx355
media-ctl -p -d /dev/media0
```

If still `-5 EIO`, next suspects: reset timing/polarity, actual power rail identity for ultra on this unit, or CCI bus/master mapping.

## Update (2027-04-16): WL2866D root cause confirmed

Runtime test on-device (build 53155631206, still `-EIO` at boot):
- `i2c-9 0x28` (WL2866D) responds; regs showed DVDD1/2=0x64 (1.2V), AVDD1/2=0x80 (2.8V), ENABLE=0x00 (all off).
- Manually enabled rails: `sudo i2cset -y 9 0x28 0x0e 0x0f`
- Manually bound sensor: `echo 14-001a | sudo tee /sys/bus/i2c/drivers/imx355/bind`
- Result: IMX355 probed/bound successfully; `media-ctl` showed `entity 171: imx355 14-001a` (`SRGGB10_1X10/3280x2464`) linked to `msm_csiphy2`.

Conclusion: missing WL2866D power control was the real blocker (not DT pinctrl/reset/MCLK for IMX355 itself).

Repo changes for next build:
- `patches/wl2866d-regulator.c` (Willsemi WL2866D regulator driver, mainline-style)
- `patches/0002-sweet-add-wl2866d-regulator.patch` (Kconfig/Makefile wiring)
- `patches/0001-sweet-add-imx355-ultra-test.patch` updated: adds `camera-pmic@28` on `&i2c9`, powers IMX355 from `wl2866d_avdd1/wl2866d_dvdd1` (best-effort rail mapping), keeps PM6150L GPIO4 DOVDD.
- `configs/kernel/sm7150-ut-v7.2.config`: `CONFIG_REGULATOR_WL2866D=y` (built-in)

If probe still fails after this build, first suspect is WL2866D rail mapping (swap avdd2/dvdd2 <-> avdd1/dvdd1).
