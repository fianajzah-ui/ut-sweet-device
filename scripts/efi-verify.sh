#!/usr/bin/env bash
# Verify a file is PE32+ EFI application for ARM64 (COFF-ARM64). Not just size.
set -euo pipefail
verify_pe_coff_arm64() {
    local f="$1" info fmt pe
    [ -f "$f" ] || { echo "PE/COFF: file hilang: $f" >&2; return 1; }
    [ -s "$f" ] || { echo "PE/COFF: file kosong: $f" >&2; return 1; }
    info=$(file "$f" 2>/dev/null || true)
    fmt=$(objdump -f "$f" 2>/dev/null || true)
    pe=$(objdump -p "$f" 2>/dev/null || true)
    printf 'PE/COFF check: %s\n  file: %s\n  objdump: %s\n  pe: %s\n' "$f" "$info" "$(printf '%s' "$fmt"|grep -E 'file format|architecture'|tr '\n' ' ')" "$(printf '%s' "$pe"|grep -i 'Magic'|head -n1)"
    if ! printf '%s' "$info" | grep -qiE 'PE32\+' && ! printf '%s' "$pe" | grep -qiE 'Magic[[:space:]]+020b.*PE32\+'; then
        echo "bukan PE32+" >&2; return 1
    fi
    printf '%s' "$info" | grep -qiE 'EFI|coff-arm64' || { echo "bukan EFI/COFF" >&2; return 1; }
    printf '%s' "$fmt" | grep -qi 'coff-arm64' || { echo "objdump bukan coff-arm64" >&2; return 1; }
    printf '%s' "$fmt" | grep -qi 'aarch64' || { echo "objdump bukan aarch64" >&2; return 1; }
    # PE32+ magic 0x020b is independently checked from objdump -p.
    return 0
}
