#!/usr/bin/env bash
# Sumber bersama untuk semua script. Tidak melakukan apa pun selain export.
set -a
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck disable=SC1091
source "$ROOT_DIR/configs/pins.env"
WORK_DIR="${WORK_DIR:-$ROOT_DIR/work}"
OUT_DIR="${OUT_DIR:-$ROOT_DIR/out}"
KERNEL_DIR="${KERNEL_DIR:-$WORK_DIR/linux}"
BUILD_DIR="${BUILD_DIR:-$WORK_DIR/build-v7.2}"
FIRMWARE_DIR="$WORK_DIR/firmware-sm7150-sweet"
GPUFW_DIR="$WORK_DIR/firmware-adreno-gpu"
ROOTFS_DIR="$WORK_DIR/rootfs"
INITRAMFS_DIR="$WORK_DIR/initramfs"
ARTIFACT_DIR="${ARTIFACT_DIR:-$OUT_DIR}"
KERNEL_VERSION="${KERNEL_VERSION:-$KERNEL_RELEASE}"
LLVM_SUFFIX_OPT="${LLVM_SUFFIX_OPT:-$KERNEL_COMPILER_SUFFIX}"
set +a
