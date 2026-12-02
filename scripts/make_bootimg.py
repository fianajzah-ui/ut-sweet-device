#!/usr/bin/env python3
"""Buat boot.img Android header v2 tanpa toolchain AOSP.

Header mengikuti struct boot_img_hdr_v2 di AOSP:
  boot_img_hdr_v0 + recovery_dtbo_size/offset/header_size + dtb_size/dtb_addr
Ukuran header = 1660 byte, lalu di-padding ke page_size.
"""
import argparse
import struct
import sys
from pathlib import Path

MAGIC = b"ANDROID!"
NAME_SIZE = 16
ARGS_SIZE = 512
ID_SIZE = 8
EXTRA_ARGS_SIZE = 1024

# 8s, 10x uint32, 16s, 512s, id[8] = 32s, 1024s, u32, u64, u32, u32, u64
HDR_FMT = "<8s10I16s512s32s1024sIQIIQ"
HDR_SIZE = struct.calcsize(HDR_FMT)


def align(data: bytes, page_size: int) -> bytes:
    pad = (-len(data)) % page_size
    return data + b"\x00" * pad


def parse_os_version(text: str) -> int:
    """A.B.C -> bit 31..11; YYYY-MM-DD -> bit 10..0."""
    if text in ("", "0", "none"):
        return 0
    if "-" in text:
        major, patch = text.split("-", 1)
        a, b, c = (int(x) & 0x7F for x in major.split("."))
        year, month = (int(x) for x in patch.split("-"))
    else:
        a, b, c = (int(x) & 0x7F for x in text.split("."))
        year, month = 2000, 1
    return ((a << 25) | (b << 18) | (c << 11) |
            (((year - 2000) & 0x7F) << 4) | (month & 0x0F))


def main() -> int:
    p = argparse.ArgumentParser()
    p.add_argument("--kernel", required=True)
    p.add_argument("--ramdisk", required=True)
    p.add_argument("--dtb", required=True)
    p.add_argument("--output", required=True)
    p.add_argument("--cmdline", required=True, help="file berisi satu baris cmdline")
    p.add_argument("--name", default="sweet")
    p.add_argument("--page-size", type=int, default=4096)
    p.add_argument("--base", default="0x00000000")
    p.add_argument("--kernel-addr", default="0x00008000")
    p.add_argument("--ramdisk-addr", default="0x01000000")
    p.add_argument("--second-addr", default="0x00000000")
    p.add_argument("--tags-addr", default="0x00000100")
    p.add_argument("--dtb-addr", default="0x01f00000")
    p.add_argument("--os-version", default="0")
    p.add_argument("--max-size", type=int, default=100663296)
    args = p.parse_args()

    kernel = Path(args.kernel).read_bytes()
    ramdisk = Path(args.ramdisk).read_bytes()
    dtb = Path(args.dtb).read_bytes()
    cmdline = Path(args.cmdline).read_text().strip().encode()

    if len(cmdline) >= ARGS_SIZE:
        raise SystemExit("cmdline terlalu panjang")
    if len(args.name.encode()) >= NAME_SIZE:
        raise SystemExit("name terlalu panjang")

    page = args.page_size
    if page not in (2048, 4096, 8192, 16384, 32768, 65536):
        raise SystemExit("page_size tidak lazim")

    # AOSP menyimpan alamat relatif terhadap base di header. Saat ini base=0,
    # tetapi jangan diam-diam salah jika pin base kelak diubah.
    base = int(args.base, 0)

    def hdr_addr(text: str) -> int:
        value = int(text, 0) - base
        if value < 0:
            raise SystemExit(f"alamat {text} lebih kecil dari base {args.base}")
        return value

    hdr = struct.pack(
        HDR_FMT,
        MAGIC,
        len(kernel), hdr_addr(args.kernel_addr),
        len(ramdisk), hdr_addr(args.ramdisk_addr),
        0, hdr_addr(args.second_addr),
        hdr_addr(args.tags_addr), page,
        2, parse_os_version(args.os_version),
        args.name.encode().ljust(NAME_SIZE, b"\x00"),
        cmdline.ljust(ARGS_SIZE, b"\x00"),
        b"\x00" * (ID_SIZE * 4),
        b"\x00" * EXTRA_ARGS_SIZE,
        0, 0, HDR_SIZE,
        len(dtb), hdr_addr(args.dtb_addr),
    )
    if len(hdr) != HDR_SIZE:
        raise SystemExit(f"ukuran header {len(hdr)} != {HDR_SIZE}")

    image = align(hdr, page)
    image += align(kernel, page)
    image += align(ramdisk, page)
    image += align(dtb, page)

    if len(image) > args.max_size:
        raise SystemExit(
            f"boot.img {len(image)} byte melebihi batas partisi {args.max_size} byte"
        )
    Path(args.output).write_bytes(image)
    print(f"boot.img: {args.output} ({len(image)} byte), header={HDR_SIZE}, page={page}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
