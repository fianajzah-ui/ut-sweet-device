# MAP-UBOOT-17A — USB NETWORK & DIRECT-TO-PC CONNECTIVITY AUDIT

**Read-only.** Termux Android (sweet) → antiX Linux via "USB tethering active". No package install, no network/USB config change, no service enable, no test file, no backup copy, no device/repo change, no commit/push. **PASS/FAIL/UNPROVEN; no invented IP; SSH not assumed.** Baseline MAP-UBOOT-16.

## Findings (measured read-only)

### 1 USB tethering interface — **FAIL / UNPROVEN**
- `ifconfig` (app + `su`): only `lo`,`wlan0`,`dummy0`,`p2p0`,`bond0`,`rmnet*`,`r_rmnet*`,`rmnet_ipa0`,`ip_vti0`,`ip6tnl0`,`ip6_vti0`,`sit0`. **No `usb0`,`rndis0`,`ncm0`,`usb-ncm`,`eth*`.** `/sys/class/net` full list no USB-net.
- `/proc/net/route`: **only `wlan0` route** `wlan0 0012A8C0 00000000 ... 00FFFFFF` (192.168.18.0/24); `wlan0 inet 192.168.18.29`. No USB-net route/gateway.
- `sys.usb.state=mtp,adb`,`sys.usb.config=mtp,adb`,`persist.sys.usb.config=adb`,`sys.usb.configfs=1`,`controller=a600000.dwc3`. `/sys/class/android_usb/android0/state=CONFIGURED`, `f_ncm` directory exists, **but no NCM network device created**; not USB tethering state. **User says USB tethering active; NOT observed read-only.**
- `wlan0` is Android Wi-Fi 192.168.18.29/24, NOT USB link; not antiX. `lo` 127.0.0.1. No USB tether interface → **USB direct link UNPROVEN; prerequisite NOT met.**

### 2 Gateway / peer relevant — **UNPROVEN** (not guessed)
- No USB gateway in `/proc/net/route`. `wlan0` gateway field `00000000` (none shown) + mask 255.255.255.0; **not antiX.** No antiX IP/hostname; `/etc/hosts` only `localhost`/`ip6-localhost`; `getent antix/antix.local` none. **No `antiX` IP invented; no `192.168.x.x` antiX guess.**
- antiX target must be read from antiX (`ip addr`,`hostname -I`,`ifconfig`,`ip route`,`hostname`,`avahi`,`/etc/hosts`) on its own console, or USB-net peer if tethering truly up; **UNPROVEN.**

### 3 antiX reachable from Termux? — **UNPROVEN** (not tested; no target)
- `ping` present; **no antiX address → cannot `ping -c1`.** `nc`/`ncat`/`socat`/`busybox` absent. **Cannot prove reachability.** `wlan0` reachability not antiX; USB-tether not observed.
- `ping 127.0.0.1` works (local only).

### 4 SSH port 22 + antiX SSH service — **UNPROVEN** (not tested; no target)
- No antiX IP; no `ssh` port-22 test performed (no `nc`; not running `ssh` to guess). **Whether antiX `sshd`/OpenSSH is installed + enabled + listening 22 + allowing `sweet`→antiX UNPROVEN.** antiX `sshd` service, `ufw`,`iptables`,`sshd_config`,`PermitRootLogin`,`AllowUsers`,`PubkeyAuthentication`,`PasswordAuthentication`,host keys UNPROVEN. SSH not assumed.

### 5 `ssh`,`scp`,`rsync` in Termux — **PASS partial**
- `/data/.../usr/bin/ssh` **PASS**; `/data/.../usr/bin/scp` **PASS** (OpenSSH; `scp` uses ssh). **`rsync` NOT present → FAIL.** `nc`/`ncat`/`socat` no. No `busybox`. `ping` yes. `fastboot`,`adb` present (not needed). `ssh -V`/`scp` read-only would be next; no login attempted.

### 6 Direct transfer to antiX disk? — **UNPROVEN; NOT proven**
- `scp`/`ssh` can copy Termux→antiX **only if** USB-net reachable + antiX `sshd:22` + auth + **antiX write permission on target path/mount**; none proven. `scp -p`/`scp -r`,`tar|ssh`,`ssh antix 'cat >...'`,`rsync`(not installed; target rsync separate) **not used.**
- `fastboot fetch`/`dd`/`mkfs` NOT a substitute; **no write, no backup copy.** `microSD`/`/sdcard` route not antiX disk. **Direct-to-disk transfer = NOT available read-only now.** `docs/00`.

### 7 Prerequisites if SSH/connection fails (do not invent)
1 antiX console read `ip -c addr`,`hostname -I`,`ip route`,`hostname`.
2 Confirm Android USB-tether truly enabled (not `mtp,adb`); a USB-net iface + address/gateway appears on BOTH sides; `sys.usb.state` includes tether/NCM/RNDIS; no tether→use `wlan0` known IP instead (not antiX USB).
3 antiX `sshd` installed+enabled+listening `0.0.0.0:22`/`:::22`,`systemctl/service status`,`ss -tlnp`,`nft/iptables/ufw` allow.
4 verify reach `ping`, then SSH `ssh -p 22 user@<antix-ip>`; auth user/pass/key; host key; `PermitRootLogin`,`AllowUsers`.
5 verify antiX target disk mounted + write permission on chosen path; space; `docs/00`.
**No package install; no `systemctl enable ssh`; no `nmcli`; no `ifconfig up`; no `ip link set`; no `dhcpcd`; no config edit; no service enable; no repo/device change.**

## PASS/FAIL/UNPROVEN summary
- USB tethering observed active: **FAIL** (not observed; `mtp,adb`,`f_ncm` no netdev).
- USB iface/route: **FAIL** no usb-ncm + no USB route; wlan0 only.
- antiX reachable: **UNPROVEN**. gateway/peer: **UNPROVEN** no IP.
- antiX SSH:22 + sshd: **UNPROVEN**.
- `ssh`/`scp`: **PASS**; `rsync`: **FAIL**.
- direct-to-disk antiX: **UNPROVEN** (not proven; no write).
- no invented IP/SSH; no config change; no install; no test file; no commit/push.

## GO/NO-GO
**NO-GO direct-to-antiX transfer.** `ssh`/`scp` tools present but **reachability + antiX SSH + auth + disk permission + USB-net unproven**; USB tethering NOT observed. **NO-GO claim.**

## Hard limits
Read-only; no install; no network/USB/service change; no enable sshd; no test file; no backup copy; no device/repo change; no `mkfs`,`mknod`,`dd`,`fastboot`,`reboot`,`lpd`; no `flash`; no commit/push; no guess. Only this report. **Stopped.**
