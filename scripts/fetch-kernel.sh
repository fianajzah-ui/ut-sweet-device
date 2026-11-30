#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

if [ "$KERNEL_REF" != "$KERNEL_COMMIT" ]; then
    echo "KERNEL_REF harus sama dengan KERNEL_COMMIT (commit dipin, bukan branch)" >&2
    exit 1
fi

mkdir -p "$WORK_DIR"
if [ ! -d "$KERNEL_DIR/.git" ]; then
    git clone --filter=blob:none "$KERNEL_REPO" "$KERNEL_DIR"
fi

cd "$KERNEL_DIR"
git fetch --depth 1 origin "$KERNEL_REF"
git checkout --detach "$KERNEL_COMMIT"

actual=$(git rev-parse HEAD)
if [ "$actual" != "$KERNEL_COMMIT" ]; then
    echo "HEAD kernel $actual != pin $KERNEL_COMMIT" >&2
    exit 1
fi
if [ -n "$(git status --porcelain)" ]; then
    echo "worktree kernel tidak bersih" >&2
    exit 1
fi
grep -q '^VERSION = 7$' Makefile
grep -q '^PATCHLEVEL = 1$' Makefile
grep -q '^SUBLEVEL = 0$' Makefile

printf 'kernel: %s @ %s (clean)\n' "$KERNEL_REF" "$actual"
