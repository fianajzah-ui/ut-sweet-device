#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

mkdir -p "$WORK_DIR"
if [ ! -d "$KERNEL_DIR/.git" ]; then
    git clone --filter=blob:none "$KERNEL_REPO" "$KERNEL_DIR"
fi
cd "$KERNEL_DIR"
git fetch --depth 1 origin "$KERNEL_REF"
git checkout --detach "$KERNEL_COMMIT"
git status --short
printf 'kernel: %s @ %s\n' "$KERNEL_REF" "$(git rev-parse HEAD)"
