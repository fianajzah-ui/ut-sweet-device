#!/usr/bin/env bash
# Unduh firmware sweet dan ZAP GPU dari sumber mainline yang dipin + checksum.
# Tidak menyentuh partisi perangkat.
set -euo pipefail
source "$(dirname "$0")/env.sh"

mkdir -p "$WORK_DIR"

fetch_archive() {
    name="$1"
    repo="$2"
    ref="$3"
    sha="$4"
    dest="$5"

    archive="$WORK_DIR/$name-$ref.tar.gz"
    repo_url="${repo%.git}"
    echo "== Firmware $name @ $ref =="
    if [ ! -f "$archive" ]; then
        curl -fsSL -o "$archive" "$repo_url/archive/$ref.tar.gz"
    fi
    printf '%s  %s\n' "$sha" "$archive" | sha512sum --check -
    rm -rf "$dest"
    mkdir -p "$dest"
    tar -xzf "$archive" --strip-components=1 -C "$dest"
}

fetch_archive \
    firmware-xiaomi-sweet \
    "$FIRMWARE_REPO" \
    "$FIRMWARE_REF" \
    "$FIRMWARE_SHA512" \
    "$FIRMWARE_DIR"

fetch_archive \
    firmware-adreno-gpu \
    "$GPUFW_REPO" \
    "$GPUFW_REF" \
    "$GPUFW_SHA512" \
    "$GPUFW_DIR"

printf 'firmware siap: %s\n' "$FIRMWARE_DIR"
printf 'gpu zap siap : %s\n' "$GPUFW_DIR/a615_zap.mbn"
