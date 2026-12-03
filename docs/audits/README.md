# Audit index

Dua koleksi audit terpisah (tidak dihapus):
- **`docs/audit/`** — seri native-mainline MAP-01…MAP-20 + sub-audit (`MAP-01A…G`,`MAP-06A/B`,`MAP-19A`,`MAP-19B`) + MAP-08..MAP-15 komponen + README.
- **`docs/audits/`** — audit existing/standalone + pmOS + `MAP-07-PARTITION-AND-INSTALLER-AUDIT`,`MAP-08-READ-ONLY-DEVICE-PARTITION-INSPECTION` (**legacy penamaan, tidak ditimpa; tidak digabung dengan native MAP-07/08 di `docs/audit`**),`FASTBOOT_BOOT_BLACK_SCREEN_ANALYSIS`,`AVB_*`,`DTBO_*`,`PMOS_*`,`STANDALONE`, dll.

Native seri indeks di `docs/audit/README.md`. **Laporan asli di `~` dipertahankan; tidak di-rewrite.** `pmOS_root` pmOS-source vs `UTROOT` native dibedakan; `STANDALONE_LINUX_ARCHITECTURE` dipertahankan tidak digabung. no runtime claim.
