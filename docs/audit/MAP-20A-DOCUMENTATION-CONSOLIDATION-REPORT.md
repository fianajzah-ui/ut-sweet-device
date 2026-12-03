# MAP-20A — Documentation Consolidation & GitHub Publication Preparation (docs only; no commit/push)

**MAP-20A, bukan MAP-21.** Bahasa Indonesia; native teknis asli. **`fianajzah-ui/ut-sweet-device`; `main`.**

## 1. Audit dokumentasi
Read README + docs + `docs/audit` + `docs/audits` + MAP-01→20. **No deletion; no MAP rewrite; no fabricated claims.** `docs/audit/` (native seri) + `docs/audits/` (existing/standalone + legacy `MAP-07-PARTITION…`,`MAP-08-READ-ONLY…`) preserved + indexed. **STANDALONE separate not merged; `pmOS_root` pmOS-source vs `UTROOT` native distinguished; `pmOS_root` legacy.** No duplication where sejenis.

## 2. Files dibuat/diubah (docs only by MAP-20A)
- `README.md` status.
- `docs/PROJECT-OVERVIEW.md`,`docs/BOOT-ARCHITECTURE.md`,`docs/ROOTFS-UTROOT.md`,`docs/DEVICE-STORAGE.md`,`docs/PROJECT-STATUS.md`.
- `docs/audit/README.md` extended MAP-01..20; `docs/audits/README.md`.
- copied `~/MAP-*.md` → `docs/audit/` (originals preserved; no rewrite; no deletion). `git diff --check`.
**Not changed by MAP-20A:** kernel,`.config`,pins,boot image,vbmeta,DTBO,`scripts/initramfs`,`scripts/build-rootfs.sh`,`native/lp-*`,`native/utroot-discovery`,etc.
**Note:** working tree also has pre-existing uncommitted **MAP-18** source/config changes (`scripts/initramfs/init`,`scripts/build-rootfs.sh`,`configs/boot/cmdline.txt`,`scripts/verify-artifacts.sh`,`scripts/build-initramfs.sh`,`scripts/make-esp.sh`,`scripts/ut-mainline.sh`,`scripts/test-utroot-contract.sh`,`docs/04`,`docs/05`,`docs/boot`,`redmi.md`,`README`,`docs/audit`). Hmm! "**Jangan mengubah source...hanya dokumentasi**" MAP-20A: **MAP-20A itself didn't change source; but combined diff includes prior MAP-18; flagged for user.**

## 3. Kontradiksi direkonsiliasi
- `pmOS_root` legacy vs `UTROOT` (MAP-16 conflict→MAP-17→MAP-18 applied).
- `scripts/initramfs/init` `LABEL_WANTED` now `UTROOT`. builder `mke2fs -L UTROOT`. cmdline `root=LABEL=UTROOT`. docs aligned.
- `STANDALONE` `UTROOT+ubuntu.img+microSD+loop+fallback` separate,not adopted.
- `boot-current` invalid vs stock `images/boot.img` verified. appended `NONE` vs signed `vbmeta`. `orange` not AVB off.
- `metadata_slot_count=2`≠A/B; sweet no A/B. no microSD/userdata-root. no `UTROOT` inside `super` assumption.
- naming `docs/audit` vs `docs/audits`; legacy MAP-07/08 kept.
- `STANDALONE`/pmOS not canonical.

## 4. Status digunakan
`VERIFIED/PARTIAL/UNPROVEN/BLOCKED/NOT FOUND LOCALLY/NOT APPLICABLE`; test `PASS/FAIL/SKIP`. **No runtime claim.** `NOT FOUND LOCALLY`≠assumption.

## 5. Mermaid
`docs/BOOT-ARCHITECTURE.md` mermaid `flowchart TD`, listed. **tandai tahapan belum runtime** (comments/text). syntax sanity checked. no render kita.

## 6. First Boot
not performed. no `fastboot boot`/`fastboot flash`/reboot. `fastboot boot` client `VERIFIED`; sweet support `UNPROVEN`. **method still needs image compatibility, recovery readiness, AVB evaluation, explicit user approval.** no flashing final.

## 7. GitHub prep checks
`git status`; `git diff`; `git diff --check` **PASS**; no secret/token/key/password; no private path data beyond existing; no private data; internal Markdown links **0 broken**; Mermaid block present; no deletion; no source-MAP changes. **only docs MAP-20A + pre-existing MAP-18 + earlier native uncommitted.**

## 8. Batas
docs only. **no build kernel/rootfs/image; no flash/reboot; no GPT/LP/userdata/partition change; no AVB change; no kernel/pin change; no download; no MAP-21; no claim runtime PASS; no commit/push.**

## 9. Files ready & user attention
Ready: main docs + `docs/audit` + `docs/audits`. Attention: pre-existing uncommitted MAP-18 + native + choose what to include; contradictions noted; `NO SAFE LOCATION PROVEN`; runtime not verified.

## 10. Proposed publication (NOT executed; wait approval)
- Ringkasan: native mainline NO HALIUM + `UTROOT` contract reconciliation + docs consolidation + preserve audits + no runtime claims.
- Commit message proposal: `docs(map-20a): consolidate native mainline UTROOT documentation and audit index`.
- Files list (docs created/updated + MAP-18 + native historical uncommitted separately noted).

**STOP.** no commit/push without explicit user approval. no MAP-21.
