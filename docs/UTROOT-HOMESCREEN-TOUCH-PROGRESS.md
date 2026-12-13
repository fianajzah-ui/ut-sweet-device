# UTROOT Homescreen Touch Diagnosis — Progress Record

Tanggal catatan: 2026-12-12 (host). Device/recovery clock di log sering berbeda
(2024-04-20 di journal device, 2026-12-08/09 di recovery repo runs), jadi urutan
dijaga lewat nama run dan checksum, bukan jam dinding saja.

## Konteks device

- Xiaomi `sweet`, Ubuntu Touch pada `UTROOT` (`sda34`, `LABEL=UTROOT`, ext4,
  `/sbin/init`, Ubuntu 24.04).
- U-Boot `cache` = `sda31` raw FAT32 ESP `esp-4096-lomiri.img`,
  `SHA256=d30948eaf495b8934888b64f87e24e74e9df2ce4d7d6da80d9508211c2d5197d`.
- `q.so` original terverifikasi/restored:
  `SHA256=c927a57463c97a0175436e41fccd0a1488fbe2b479e4ba3c0f700c417050a533`.
- Tidak ada PC; semua flashing lewat OrangeFox recovery + OTG/micro-SD.
  Output project di OTG: `/storage/1234-5678/UTROOT-Sweet`.
- Semua artifact dibangun lewat GitHub Actions di repo test
  `fianajzah-ui/utroot-diagnostic-clean-test` (per-branch per-artifact), tidak
  pernah di-merge ke repo original. Checkout original
  (`ut-sweet-device`) tidak disentuh sesi ini.

## Pencapaian yang sudah terbukti di device

1. **Homescreen Lomiri tercapai** dengan cursor mouse bisa bergerak; Wizard
   touchscreen bekerja sampai `finishedPage`.
2. **Touchscreen sehat di lapisan input**: `Goodix GTX8 Capacitive
   TouchScreen` di `/dev/input/event2` terdaftar di setiap boot; kalibrasi/
   pemetaan koordinat benar — terbukti cursor mouse "keluar" tepat dari titik
   sentuh terakhir (mouse relatif melanjutkan dari posisi absolut terakhir
   yang ditetapkan touch).
3. **`SwipeArea` launcher siap**: log
   `[UTROOT-TOUCH] launcherSwipe ready available=true width=42 height=2337`
   muncul di boot-boot instrumentasi.
4. **Mouse path terpisah terpetakan sebagian**: klik kiri sendiri tidak sampai
   ke `DNDArea` sebagai press; klik kiri saat kanan ditahan tercatat
   `button=1 buttons=3` lalu launch terjadi, sesudah itu app bisa langsung
   berhenti/black (`lomiri-system-settings`, `morph-browser`). Ini belum
   selesai dan terpisah dari masalah gesture touch.

## Masalah utama yang masih terbuka

- **Gesture tepi kiri homescreen tidak pernah tercatat** di `SwipeArea`:
  di semua capture valid, `launcherSwipe distance=0`, `stageGesture=0`,
  press launcher dari touch = 0, padahal Wizard selesai dan touchscreen
  terdaftar benar. Icon launcher memang default tersembunyi; panel hanya
  terbuka lewat swipe tepi kiri.
- App yang di-launch (via mouse) bisa langsung stop/black; keyboard/
  `maliit-server` runtime belum terbukti sehat (pernah ada restart-loop lama
  karena predictor DB). Belum ada patch rendering/GPU yang terverifikasi.

## Evolusi diagnostic dan pelajaran capture

| Versi | Kelemahan capture yang terbukti |
|---|---|
| Homescreen diagnostic | hanya 300 baris terakhir journal |
| Launcher click diagnostic v2 | `journalctl -b -1` + `head -n 5000`; kadang total hanya 1 baris (run2337, run7194) |
| v3 | gabung semua boot tapi `head -n 5000` — segmen yang benar bisa terpotong |
| v4 | gabung semua file journal tapi `tail -n 5000` mengikuti urutan glob yang salah; segmen terbaru terlewat (run3099) |
| v5 | semua file journal persisten urut mtime lama→baru, baris UTROOT lengkap tanpa head/tail. Caveat: glob `*.journal` tidak membaca file arsip `*.journal~`; capture per-boot (`--directory`) yang melengkapinya |
| v6 | sama dengan v5 + pola `UTROOT-STATE`. Capture per-boot `-1/-2/-3` di chroot recovery masih bisa kosong; all-files adalah jalur bukti yang andal |

Aturan yang dipakai sekarang: fokus analisis pada 5 boot terbaru
(`journal-list-boots` tail + segmen terakhir all-files), bukan membedah semua
log lama.

## Patch yang sudah terpasang/terverifikasi (artifact di OTG `UTROOT-Sweet`)

| Artifact | SHA256 (prefix) | Status di device |
|---|---|---|
| `utroot-launcher-delegate-width-guard.zip` | `73a8e8e0…` | diterapkan; guard `width: parent ? …` |
| `utroot-launcher-click-fix.zip` | `453d9942…` | diterapkan (`PATCHED`) |
| `utroot-launcher-click-fix-v2.zip` | `f961dae4…` | diterapkan (`PATCHED`) |
| `utroot-launcher-click-log-v3.zip` | `655b8f34…` | diterapkan; `LauncherPanel.qml` terpasang size 47133, sha `0bec4d98…` |
| `utroot-touch-log-v1.zip` | `c9074a2a…` | diterapkan; `Launcher.qml` size 21729 sha `bbb49349…`, `Shell.qml` size 40130 sha `7e6c9408…` (backup original di `touch-log-run-1796732114/backup`) |
| `utroot-shell-state-log-v1.zip` | `0bba1c79…` | **BUG**: handler `onActiveChanged` duplikat di Wizard → Lomiri irrecoverable error (`Shell.qml:838 Property value set multiple times`). Jangan dipakai |
| `utroot-shell-state-log-v2.zip` | `1be8f361…` | perbaikan v1: duplikat dihapus, log dipindah ke dalam handler Wizard yang sudah ada. Di device: run `shell-state-log-run-1796739964` = `PATCHED`, Shell terpasang size 41704 sha `2e967538…` |
| `utroot-launcher-click-diagnostic-v6.zip` | `6165677c…` | diagnostic capture UTROOT-STATE |
| `utroot-touch-probe-v1.zip` | `85964853…` | probe pemisah delivery-vs-registration (lihat bagian Probe di bawah); boot pertama (v6 run-1796740672): `leftProbe ready` ada, `pressed` nihil — enabled probe di homescreen belum terbukti |
| `utroot-touch-probe-v2.zip` | `14cd7c0d…` | tambahan atas v1: log `enabledChanged` probe + log `stateChanged` di dalam handler root yang sudah ada; CI run `49044140698`. Boot v2: probe terbukti `enabled=true`/`state=""`, `pressed` tetap nihil — putus di titik A (sebelum scene QML) |
| `utroot-touch-surface-probe-v1.zip` | `5b139c63…` | probe fokus surface di Shell.qml (snapshot fokus + visibilitas Wizard/Tutorial/notifications); CI run `49045866984`; di OTG kini di `modules/` |
| `utroot-launcher-click-diagnostic-v7.zip` | `326c934e…` | diagnostic v6 + output run ke folder `logs/` + hitungan `surfaceProbe`; CI run `49046144070`; di OTG kini di `modules/` |
| `utroot-touch-fix-v1.zip` | `349d227a…` | modul workaround: MouseArea paling atas di Shell yang mendeteksi swipe tepi kiri sendiri lalu `launcher.show()`; CI run `49047621675`; di OTG di `modules/`. Boot v1: `touchFix ready` ada, `pressed` nihil — sentuhan berhenti di bawah scene Shell |
| `utroot-touch-fix-v2.zip` | `48e5ecc6…` | tambahan atas v1: Timer yang menyetel `wizard.required=false` sekali saat Wizard sudah hidden + launcher di homescreen, memicu unload Loader Wizard; CI run `49052289608`; di OTG di `modules/`. Boot v2: Timer terbukti jalan (`wizardUnload` tercatat) tetapi Loader tidak unload (`wizard active=false` tidak pernah muncul) |
| `utroot-wizard-marker-fix-v1.zip` | `776e2132…` | akar masalah: `System.wizardEnabled` berbasis file `~/.config/lomiri/wizard-has-run` (isi harus sama persis dengan `/usr/share/click/frameworks/current`); modul ini membuat marker itu dari recovery dengan isi framework asli + kepemilikan phablet; CI run `49053719160`; di OTG di `modules/`. Di device terbukti bekerja: Wizard tidak muncul lagi dan sentuhan homescreen masuk |
| `utroot-no-lock-fix-v1.zip` | `047efc35…` | bypass lockscreen khusus device test pemilik: satu binding `forcedUnlock: true` di integrated greeter Shell.qml (sebelumnya `wizard.active \|\| mode==="full-shell"`); tanpa passcode yang pernah disetel dan OSK yang tidak pernah muncul, boot langsung ke homescreen; reversible dari backup Shell.qml di run-nya; CI run `49055823487`; di OTG di `modules/`. Di device terbukti: sentuh homescreen bekerja (`launcherSwipe distance` ratusan baris, panel terseret terbuka) |
| `utroot-launcher-click-diagnostic-v8.zip` | `b803e696…` | diagnostic khusus crash app: file `journal-all-files.appcrash-filtered.txt` (stderr settings/morph/maliit, AppArmor DENIED, segfault, EGL/dlopen, permission home) + seksi rootfs checks (kepemilikan home/.cache/.presage, libEGL/GLES, profil apparmor, desktop files); CI run `49057639880`; di OTG di `modules/`, output run di `logs/` |
| `utroot-home-fix-v1.zip` | `820502ea…` | perbaikan kepemilikan `/home/phablet` (`chown -R` ke phablet dari passwd rootfs) + pembuatan dir data yang hilang (`.cache`, `.presage`, `.local/share/{maliit,lomiri,folks,morph-browser}`, `.cache/fontconfig`); mode file tidak diubah; CI run `49059503377`; di OTG di `modules/`. Di device terbukti bekerja: keyboard virtual akhirnya muncul, browser/settings tidak langsung mati — tetapi surface app menjadi hitam |
| `utroot-egl-link-fix-v1.zip` | `181ce7d4…` | kandidat penyebab surface hitam: client Mir/QPA semua app mencatat `dlopen failed: libEGL.so/libGLESv2.so not found`; modul ini mencatat isi lib dir rootfs ke run log lalu membuat symlink nama tak berversi ke `.so.1` yang ada (tanpa menimpa apa pun) + mencoba ldconfig di chroot; CI run `49069848178`; di OTG di `modules/`. Di device terbukti **bukan** penyebabnya: symlink sudah ada sejak awal, patch tidak mengubah apa pun (`created=0`) dan gejala hitam tetap |
| `utroot-app-render-fix-v1.zip` | `8357e673…` | fix render langsung dari bukti v8: Morph `--disable-gpu` di desktop file + override service maliit-server `QT_QUICK_BACKEND=software`/`LIBGL_ALWAYS_SOFTWARE=1`; modul ini juga mencatat semua kemunculan `BrightnessItem` di QML settings untuk fix Settings berikutnya (Settings tidak dipatch di modul ini); CI run `49071970755`; di OTG di `modules/`. Di device: terpasang benar tetapi perilaku tidak berubah (keyboard tap tetap hitam, browser tetap hitam, Settings tetap abort) |
| `utroot-app-software-fix-v1.zip` | `1c44a77f…` | software rendering sesi untuk semua app QtQuick via `~/.config/environment.d/10-software-render.conf` + guard `BrightnessItem` di QML Settings (hanya bila satu instansiasi sederhana tanpa referensi id; file lain dicatat `SKIP`); CI run `49073843517`; di OTG di `modules/`. Di device: regresi teramati (app di stage/spread samping tidak muncul sesudah digeser, sentuh + slide atas tetap normal); pencarian BrightnessItem di direktori yang dicari tidak menemukan apa pun |
| `utroot-app-software-revert-v1.zip` | `0c080b85…` | revert environment.d software-render sesi saja (file di-backup ke run `logs/` lalu dihapus); flag Morph dan override maliit dari app-render-fix tidak disentuh; CI run `49074600231`; di OTG di `modules/` |
| `utroot-keyboard-recover-fix-v1.zip` | `4910f445…` | fix langsung dari pola terbaru: Timer Shell mendaur ulang surface input (`enabled` off/on sekali) bila keyboard tampil hitam di drawer (kondisi `inputMethod.visible && launcher.state=="drawer"` selama ~1.5s), plus pencarian `BrightnessItem` di seluruh `/usr/share`+`/usr/lib` QML dengan guard transform aman (hanya satu instansiasi tanpa referensi id); CI run `49076135125`; di OTG di `modules/`. Di device terbukti cacat: `cycle on` tidak pernah tercapai (counter ter-reset saat invisible) |
| `utroot-keyboard-recover-fix-v2.zip` | `e5bc58ee…` | perbaikan timer v1: mesin-state fase `watch`/`off` yang selalu menyalakan lagi dua tick sesudah off apa pun status visible-nya (marker `keyboardRecover2 cycle off/on` berpasangan); pencarian BrightnessItem ditargetkan per direktori settings tanpa batas jumlah file + konteks baris; CI run `49078153861`; di OTG di `modules/`. Di device terbukti berputar terus (`cycle off/on` 82 pasang, berkedip) karena siklus diulang selama keyboard terlihat |
| `utroot-keyboard-recover-fix-v3.zip` | `2419e8ea…` | timer sekali per kemunculan keyboard (flag `cycled` sampai keyboard hilang lalu muncul lagi) + reset default keyboard bawaan: hapus dconf user (di-backup) agar setting input diinisialisasi ulang, set AccountsService `Language=en_US.UTF-8` untuk layout qwerty en-US menggantikan fallback alfabetis; pencarian BrightnessItem diperluas; CI run `49080117033`; di OTG di `modules/`. Di device: siklus tercatat sekali per kemunculan (3 pasang) tetapi keyboard tetap berkedip sekali tiap tampil dan tetap alfabetis |
| `utroot-keyboard-layout-fix-v1.zip` | `20cd1730…` | cabut blok Timer keyboard-recover dari Shell.qml (menghentikan kedip siklus) + catat landscape layout maliit rootfs ke run log + set `layout=en_us` hanya bila key `layout=` jelas ditemukan di config maliit yang ada; CI run `49082378658`; di OTG di `modules/`. Di device: timer tercabut (kedip berhenti) tetapi keyboard tetap alfabetis — tidak ada key `layout=` yang bisa dipaksa di config yang ditemukan, dan permukaan keyboard tetap hitam sejak tampil
| `utroot-layout-settings-fix-v1.zip` | `bdd40b9a…` | gabungan sekali jalan: cabut Timer keyboard-recover + paksa `layout=en_us` bila key-nya ada + nonaktifkan metadata plugin brightness Settings (`.plugin` → `.disabled`, di-backup) agar konstruktor BrightnessItem tidak jalan; HIT binary settings juga dicatat; CI run `49082955544`; di OTG di `modules/`. Di device: timer tercabut, tetapi tidak ada key `layout=` yang bisa di-set dan tidak ada metadata `.plugin` brightness — plugin-nya ternyata library `libbrightness-plugin.so` |
| `utroot-settings-brightness-fix-v1.zip` | `a3fca9e2…` | nonaktifkan library plugin brightness itu sendiri (`*bright*plugin*.so` → `.disabled`, termasuk target symlink-nya, di-backup) agar konstruktor BrightnessItem yang membaca `ubuntu.widi.supported` null tidak jalan; modul ini juga mencatat daftar file layout maliit (`keys/`, `languages/`) untuk penargetan qwerty berikutnya; CI run `49088285173`; di OTG di `modules/`. Di device: library berhasil dinonaktifkan tetapi Settings **tetap** langsung keluar — BrightnessItem ternyata dimuat dari tempat lain (metadata plugin masih aktif menunjuk library yang hilang) |
| `utroot-settings-brightness-fix-v2.zip` | `54387bf4…` | koreksi v1: pulihkan `libbrightness-plugin.so` dari `.disabled`, lalu nonaktifkan metadata `brightness.settings` (`.settings` → `.settings.disabled`, plugin lain seperti background tidak disentuh) agar loader Settings tidak memuat plugin brightness sama sekali; CI run `49091045015`; di OTG di `modules/` |
| `utroot-app-display-diagnostic-v1.zip` | `5f050e8b…` | diagnostic khusus app+display (read-only, output `logs/`): inventaris lib EGL/GLES/GL + Mali/Qualcomm (lokasi, symlink rusak, resolusi nama, cache ldconfig, paket pemilik di status dpkg), service maliit (unit, start/stop/exit dari journal, dependency `ldd`, environment), lifecycle launcher app + coredump + audit AppArmor, sesi Lomiri + plugin platform Qt + library Mir + baris EGL/DRM compositor; CI run `49095866345`; di OTG di `modules/` |
| `utroot-mir-client-buffer-diagnostic-v1.zip` | `6a371545…` | diagnostic khusus jalur Mir client buffer (read-only, output `logs/`): inventaris file Mir (libmirclient, mir1, mirserver, mir.conf, surfacelayout; symlink rusak), resolusi nama libEGL/libGLESv2/libGL/libgbm (RESOLVES/ABSENT/BROKEN_SYMLINK), daftar Mali/Qualcomm/drm file, ldconfig cache hits, paket pemilik di status dpkg, best-effort ldd maliit-server, config mir.conf, bounded tail (last 64 KiB) dari journal (baris mirserver/client/plane/buffer) dan LightDM/compositor log (baris egl/gles/gbm/drm/mir); CI run `49102243206`; di OTG di `modules/` |
| `utroot-mirclient-symlink-repair-v1.zip` | `a3b8e227…` | perbaikan minimal berbasis output diagnn Mir client buffer: ditemukan symlink dangling `/usr/lib/aarch64-linux-gnu/libmirclient.so.9 -> libmir1client.so.9` (targetnya hilang, padahal paket `libmir1client9` tercatat terpasang); modul ini backup target symlink ke `logs/<run>/backup/` lalu hapus symlink tersebut; idempotent (run berikutnya NO_CHANGE); CI run `49104247238`; di OTG di `modules/` |
| `utroot-android-property-store-probe-v1.zip` | `6eb877d9…` | probe lokasi Android property store (read-only): cari `/data/local.prop`, `/etc/properties`, `/system/etc/properties`, dir `/data/property`, dan binary `setprop`/`getprop`; output ke `logs/`; CI run `49106260938`; di OTG di `modules/` |
| `utroot-ph1-diagnostic-v1.zip` |  | Phase 1 diagnostic (read-only): environment (cmdline, uname), filesystem (stat/df/dmesg), identity/ownership (getent/id/ls-ldn), Presage (.presage/lm.db status), Maliit (journal excerpt), BrightnessItem (journal excerpt); output ke logs/; CI run build-pending; di OTG di `modules/` |
| `utroot-settings-brightnesspage-guard-v1.zip` | `899f9c4d…` | guard untuk Settings: hapus instansiasi `BrightnessItem` dari `/usr/share/lomiri-system-settings/BrightnessPage.qml` (backup dulu; isi jadi `Item { }`) karena konstruktornya selalu abort; CI run `49109759633`; di OTG di `modules/` |
| `utroot-launcher-click-diagnostic-v9.zip` | `748ef469…` | diagnostic v8 + ekor journal penuh boot terakhir (tanpa filter, 800–1000 baris terakhir per boot + kernel) dan state file airplane/rfkill/ofono/NetworkManager untuk kasus restart loop sesudah airplane mode; CI run `49061407324`; di OTG di `modules/`, output run di `logs/` |
| `utroot-unairplane-fix-v1.zip` | `813d2484…` | matikan lagi state airplane mode dari recovery: rfkill files → `0`, NetworkManager `Networking/Wireless/WWANEnabled=true`, ofono+bluetooth `Powered=true`/`Online=true` (hanya key yang sudah ada), backup state asli di run `logs/`; CI run `49061756197` |

Pelajaran dari bug v1 (wajib untuk patch QML berikutnya): sebelum CI,
validasi di file asli device bahwa handler yang akan disisipkan belum ada di
objek yang sama, dan hitung handler sejenis (`onActiveChanged:` harus tepat
1 di Wizard). Test lokal dengan file Shell/Launcher asli sekarang jadi
langkah wajib, bukan hanya fake shapes di workflow.

## Temuan state boot terbaru (diagnostic v6 run-1796740672)

Boot dengan state-log v2 (lomiri pid1833, clock device 15:43–15:47):

```text
inputMethod visible=false enabled=true z=11 hasSurface=false
tutorial pausedChanged paused=true running=false delayed=false launcherEnabled=true
wizard active=true launcherAvailable=true tutorialRunning=false waitingOnGreeter=false
shell hasTouchscreen=true hasMouse=true hasKeyboard=true
launcherSwipe ready available=true width=42 height=2337
Wizard ... finishedPage (kernel 188s)
distance/pressed setelah finishedPage: tetap 0
```

Yang **tidak** berubah sepanjang boot itu:

- Tidak ada baris perubahan `launcher available=` → `available` tetap `true`.
- Tidak ada baris perubahan `dragArea enabled=` → tetap `true`.
- Tidak ada baris `waitingOnGreeter=` → tetap `false`.
- Tidak ada `tutorial running=` → tutorial tidak pernah jalan
  (`paused=true` terus karena `wizard.active` tetap `true` di sesi itu;
  tidak ada baris `wizard active=false` setelah `finishedPage`).
- `inputmethod visible` tidak pernah berubah → OSK surface tidak tampil dan
  bukan penyebab konsumsi touch di boot ini.

Kesimpulan saat ini: **semua gate di lapisan QML terbuka**, namun
`SwipeArea` tetap tidak menerima distance. Titik putus berada di bawah
lapisan state QML, antara posisi pointer Mir dan pengiriman gesture ke
`SwipeArea` (TouchRegistry / surface delivery). Petunjuk sekunder dari log
lama: `Panel.qml:102 focusedPersistentSurfaceId of null` di 32 boot unik
(~53 detik, start-up); 341 frame `goodix-gtx8 touch data checksum error` di
journal gabungan lama (driver kernel membuang sebagian paket — efeknya tidak
khusus homescreen, Wizard tetap jalan). Bukan tersangka utama:
`OrientedShell:310 Unable to assign [undefined] to bool` adalah untuk
`supportsMultiColorLed`, bukan hitungan touchscreen.

## Probe v1 — memisahkan delivery dari registrasi (dibangun, menunggu satu boot)

Pertanyaan yang tersisa persis satu: sentuhan tepi kiri berhenti di
lapisan mana?

```text
jari → Goodix → kernel/evdev → posisi pointer Mir → (A) scene QML shell
     → (B) registrasi TouchRegistry pada SwipeArea (C++) → (C) logic drag Launcher.qml
```

Yang sudah terbukti sehat: semua sebelum (A), Wizard, dan semua gate
state di (C). Probe v1 (`utroot-touch-probe-v1.zip`) hanya menambah
logging di `Launcher.qml` (file original di-backup dulu ke
`touch-probe-run-<id>/backup/`):

1. **`leftProbe`** — MouseArea polos selebar `dragAreaWidth` di tepi kiri,
   dideklarasikan **di bawah** SwipeArea. Hanya aktif saat launcher
   tersembunyi (`root.state == ""`), jadi icon yang terlihat tidak pernah
   terhalang probe. Mencatat `ready` (self-check), `pressed`, `moved`,
   `released`.
2. **`dragArea draggingChanged`** — satu baris log di dalam handler
   `onDraggingChanged` dragArea yang **sudah ada** (dicari dari
   `id: dragArea` ke depan, karena file yang sama punya handler sejenis
   lebih awal di objek lain). Patch memverifikasi jumlah handler tidak
   berubah sebelum memasang.

Semua baris probe memakai prefix `[UTROOT-TOUCH]`, jadi diagnostic v6
yang sudah ada langsung menangkapnya tanpa versi diagnostic baru.

### Cara membaca hasilnya (satu boot ke homescreen, tanpa swipe berulang)

| Yang terlihat di journal | Artinya | Putus di |
|---|---|---|
| `probe leftProbe ready` **tidak ada** | probe gagal load — salah alat, jangan disimpulkan | alat diagnosis |
| `leftProbe pressed/moved` ada, `draggingChanged` + `distance` tidak ada | touch sampai ke scene QML, SwipeArea tidak menerima | (B) registrasi TouchRegistry/SwipeArea |
| tidak ada `leftProbe pressed` sama sekali (ready ada) | touch tidak sampai ke scene QML shell di tepi kiri | (A) surface delivery/fokus Mir |
| `draggingChanged`/`distance` muncul | SwipeArea bekerja; masalah di logic sesudahnya | (C) logic drag/state |

### Hasil boot pertama (probe v1) dan perubahan v2

Boot pertama dengan probe (diagnostic v6 run-1796740672) membuktikan
probe ter-load (`leftProbe ready` muncul, sha terpasang
`20ad1a15…` sesuai hasil test lokal) tetapi tidak ada
`pressed/moved/released`, `draggingChanged`, maupun `distance` setelah
`finishedPage`. Satu keraguan yang tersisa dari v1: snapshot `ready`
menunjukkan `enabled=false` (masih di Wizard), dan perubahan
enabled/state tidak dicatat. Probe v2 menutup keraguan itu dengan log
`enabledChanged` pada probe dan log `stateChanged` yang disisipkan
**di dalam** handler root `onStateChanged` yang sudah ada (bukan
handler baru — pelajaran dari bug state-log v1). Jika pada boot v2
probe terbukti `enabled=true` dengan `state=""` di homescreen tetapi
`pressed` tetap nihil, putus berada sebelum scene QML shell.

Urutan pakai: flash probe (`PATCHED`) → boot UT, selesaikan Wizard sampai
homescreen, diamkan ~20 detik → shutdown bersih → flash diagnostic v6 →
baca baris `[UTROOT-TOUCH] probe …`.

### Hasil boot probe v2 dan probe surface

Boot probe v2 (diagnostic v6 run-1796773156) mengunci titik A: probe
terbukti `enabled=true` dengan `state=""` di homescreen (baris
`enabledChanged` + `stateChanged`), Wizard selesai (`finishedPage`),
tetapi `pressed/moved/released`, `draggingChanged`, dan `distance`
tetap nihil. Overlay Tutorial sudah dicek dari source: tidak punya
MouseArea pemblokir dan loader-nya hidden saat `paused`.

Probe surface v1 (`utroot-touch-surface-probe-v1`) melanjutkan satu
lapis lagi di Shell.qml: snapshot fokus
(`topLevelSurfaceList.focusedWindow.surface.persistentId` +
`panelState.focusedPersistentSurfaceId`) di dalam
`Component.onCompleted` yang sudah ada, plus handler perubahan
visibilitas Wizard, aktivitas Tutorial, dan `useModal` Notifications.
Diagnostic v7 adalah v6 dengan output run diarahkan ke folder `logs/`
dan hitungan `surfaceProbe` eksplisit. Konvensi folder OTG sejak
build ini: ZIP modul di `modules/`, output run di `logs/` (file lama
di root tidak dipindah agar path historis tetap valid).

Hasil probe surface v1 (diagnostic v7 run-1796774335): hanya satu baris
`surfaceProbe snapshot` terekam — saat Wizard masih aktif —
`focusWindow=yes` tetapi `surfaceId=none` dan `persistentId` kosong;
tidak ada perubahan visible/active Wizard, Tutorial, maupun modal
Notifications sepanjang boot. Fokus saat homescreen sendiri belum
tersampling karena pemicu snapshot tidak berubah setelah
`finishedPage`.

### Touch fix v1 — workaround di scene paling atas

Karena pengecekan lapisan QML sudah mentok (semua gate terbuka, probe
terbukti enabled, sentuhan tetap tidak sampai ke item Launcher), modul
fix v1 mengambil jalur berbeda: satu MouseArea dideklarasikan paling
akhir di Shell (di atas Wizard/Tutorial/Launcher), aktif hanya saat
launcher tersembunyi. Sentuhan biasa tidak diterima
(`mouse.accepted=false`, propagasi seperti semula); khusus sentuhan
yang mulai di tepi kiri (x < 60px) diterima dan, bila bergerak ke
kanan > 80px, memanggil `launcher.show()` sekali per sentuhan. Semua
press/move/release dicatat sebagai `[UTROOT-TOUCH] touchFix …`.
Jika modul ini yang membuka panel, workaround terbukti bekerja dan
akar masalah ada di bawahnya (registrasi SwipeArea/TouchRegistry).
Jika modul ini pun tidak menerima press apa pun (baris `ready`
hadir), sentuhan berhenti di bawah scene Shell (dispatch/fokus
surface Mir) dan fix harus dikerjakan di level qtmir/Mir.

Koreksi mekanisme (dari source plugin Wizard `System.cpp`): timer
fix v2 memang tercatat jalan (`wizardUnload required=false …` di boot
pid1826), tetapi Loader tidak pernah unload — tidak ada baris
`wizard active=false` sesudahnya. `wizardEnabled()` membaca keberadaan
file marker dan membandingkan isinya dengan framework saat ini; bila
file tidak bisa dibuat proses phablet (kegagalan tulis di home
phablet juga terlihat di log awal: `.profile`/`.config` permission
denied), nilainya tetap true selamanya dan Wizard jalan setiap boot.
Marker fix v1 membuat file itu sekali dari recovery dengan isi
framework persis (deref symlink via `cat`) dan kepemilikan phablet,
lalu memverifikasinya dengan `cmp`.

Hasil boot touch fix v1 (diagnostic v7 run-1796777460): modul ter-load
(`touchFix ready`), launcher terbukti `state=""` + probe enabled,
Wizard selesai (`finishedPage`), tetapi `touchFix pressed` tetap
nihil. Mekanisme yang cocok dari source: Wizard di-`hide()` saat
selesai, namun animasi sembunyinya tidak pernah selesai di surface
yang sudah tidak terpakai, sehingga `required` tidak pernah menjadi
false, Loader Wizard tidak pernah unload, dan window Wizard yang
tak terlihat itu tetap memegang fokus sentuhan di homescreen.
Touch fix v2 menambahkan Timer 2 detik di Shell: bila
`wizard.active && !wizard.shown && launcher.state == ""`, ia
menyetel `wizard.required = false` sekali (jalur resmi
`onRequiredChanged` → `System.wizardEnabled=false` → Loader unload).

Sesudah marker fix bekerja di device, konsekuensinya adalah
lockscreen greeter menjadi aktif normal — tetapi di device ini
passcode tidak pernah disetel dan OSK tidak pernah muncul sejak awal
(diduga keluarga kegagalan tulis home phablet yang sama: cache/db
maliit tidak bisa dibuat). Modul no-lock fix v1 melewati kunci itu
untuk device test ini; perbaikan kepemilikan home + maliit/OSK tetap
pekerjaan terpisah sesudah akses homescreen pulih.

Sesudah no-lock aktif di device, pola app yang tersisa tercatat
jelas: `lomiri-system-settings` start→stop dalam ~0.8–1.0 detik
berulang, `morph-browser` ~0.16 detik, dan `maliit-server`
restart-loop tiap ~0.2 detik dengan error `libEGL.so not found` +
gagal membuat `~/.cache` (Permission denied) + predictor gagal
init — keyboard virtual memang masuk kelas crash app yang sama.
Diagnostic v8 dibuat untuk menangkap penyebabnya dari journal yang
sama (termasuk status kepemilikan home dan keberadaan lib/profil)
sebelum memutuskan urutan fix-nya.

Penyebab crash per app dari diagnostic v8 sudah terpisah:
`maliit-server` abort oleh PredictorRegistryException karena
`~/.presage/lm.db` tidak bisa dibuka/dibuat; `morph-browser` mati
karena gagal membuat profile directory; keduanya keluarga
kegagalan tulis home yang sama. Yang terpisah adalah Settings:
abort `std::logic_error` di konstruktor BrightnessItem karena
`ubuntu.widi.supported` bernilai null di port mainline ini (fitur
wireless-display tidak ada) — home fix saja tidak akan menyembuhkan
Settings. AppArmor audit DENIED asli berjumlah 0 di capture v8
(AppArmor tidak aktif di rootfs ini), dan kegagalan dlopen
libEGL/libGLES muncul juga di app yang sehat sehingga bukan
penyebab fatal yang terbukti.

Sesudah airplane mode diaktifkan secara tidak sengaja, device
restart berulang sesudah ~2 menit di homescreen dan boot-boot
terakhir menyusut sampai ~33 detik (list-boots). Capture v8 tidak
menemukan watchdog/panic di file terfilternya — penyebab restart
belum tertangkap filter lama, karena itu diagnostic v9 menangkap
ekor journal penuh boot terakhir tanpa filter. Modul
un-airplane-fix v1 dibuat untuk mengembalikan state radio aktif
dari recovery tanpa perlu masuk UT.

Sesudah home fix di device, keyboard virtual muncul untuk pertama
kali (layout alfabetis fallback, bukan qwerty), tetapi menyentuh
tombolnya membuat layar hitam; browser termuat lalu hitam; Settings
juga hitam dan tidak keluar sendiri. Timer v1 tidak pernah sampai
ke `cycle on` (counter ter-reset saat invisible); timer v2 sampai
berputar terus 82 pasang off/on sehingga keyboard berkedip. Klarifikasi urutan terbaru
dari pengguna: keyboard dibuka pertama kali dari pencarian launcher
(belum ada app terbuka) dan **langsung hitam begitu tampil**;
slide dari tepi kanan maupun dari atas sama-sama membatalkannya
dan memulihkan homescreen — jadi hitamnya adalah presentasi
surface input itu sendiri sejak frame pertama, bukan app di
belakangnya dan bukan akibat ketukan.
Symlink EGL terbukti bukan penyebab (sudah ada sejak awal, patch
`created=0`); app-render-fix memakai software rendering sebagai
percobaan langsung berikutnya. Di device app-render-fix terpasang
benar tetapi tidak mengubah perilaku (keyboard tap tetap hitam,
browser tetap hitam, Settings tetap abort BrightnessItem), dan
pencarian BrightnessItem di modul itu tidak menemukan file pada
direktori yang dicari. App-software-fix memperluas pencarian ke
seluruh `/usr/share` dan `/usr/lib` QML serta software rendering
tingkat sesi. Belum terbukti penyebab final sampai boot sesudahnya
dijalankan.

Sesudah modul gabungan layout+settings di device, timer kedip
sudah tercabut, tetapi keyboard tetap alfabetis (tidak ada key
`layout=` yang bisa dipaksa di config yang ditemukan) dan Settings
tetap abort — plugin brightness-nya ternyata library
`libbrightness-plugin.so` (tercatat dari HIT binary modul gabungan),
bukan file metadata `.plugin`, sehingga menonaktifkan library-nya
langsung adalah langkah berikutnya.

Belum diselesaikan (jangan diklaim): gesture homescreen terbukti
masuk sesudah marker fix, tetapi pemakaian penuh (klik kiri mouse
normal, app tidak langsung black, keyboard/maliit runtime sehat,
frame time konsisten ringan — masih ada sampel 486–566 ms di
beberapa boot) belum terbukti selesai.
