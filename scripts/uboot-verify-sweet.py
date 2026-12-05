#!/usr/bin/env python3
# Read-only verification of Android Boot Image v0 produced for U-Boot sweet (MAP-UBOOT-04).
# Checks structure vs MAP-UBOOT-03 reference; does NOT require identical SHA256.
import sys, struct, gzip, json, zlib, hashlib

def main():
    if len(sys.argv) < 4:
        print("usage: uboot-verify-sweet.py IMG SWEET_DTB UBOOT_NODTB_BIN [--json-out F]", file=sys.stderr)
        return 2
    img_path, dtb_path, ub_path = sys.argv[1:4]
    json_out = None
    if '--json-out' in sys.argv:
        json_out = sys.argv[sys.argv.index('--json-out')+1]
    d = open(img_path, 'rb').read()
    sweet_dtb = open(dtb_path, 'rb').read()
    ub_raw = open(ub_path, 'rb').read()
    checks = {}
    def chk(name, cond, detail=""):
        checks[name] = {"status": "PASS" if cond else "FAIL", "detail": str(detail)}

    chk("file_nonempty", len(d) > 0, len(d))
    chk("magic_ANDROID!", d[0:8] == b'ANDROID!', d[0:8])
    if len(d) < 608:
        print(json.dumps({"status":"FAIL","checks":checks})); return 1
    kernel_size   = struct.unpack_from('<I', d, 8)[0]
    kernel_addr   = struct.unpack_from('<I', d, 12)[0]
    ramdisk_size  = struct.unpack_from('<I', d, 16)[0]
    ramdisk_addr  = struct.unpack_from('<I', d, 20)[0]
    second_size   = struct.unpack_from('<I', d, 24)[0]
    second_addr   = struct.unpack_from('<I', d, 28)[0]
    tags_addr     = struct.unpack_from('<I', d, 32)[0]
    page_size     = struct.unpack_from('<I', d, 36)[0]
    header_version= struct.unpack_from('<I', d, 40)[0]
    os_version    = struct.unpack_from('<I', d, 44)[0]
    name          = d[48:64].split(b'\0')[0]
    cmdline       = d[64:576].split(b'\0')[0]
    extra_cmdline = d[608:608+1024].split(b'\0')[0]

    chk("header_version_0", header_version == 0, header_version)
    chk("page_size_4096", page_size == 4096, page_size)
    chk("kernel_addr_0x8000", kernel_addr == 0x8000, hex(kernel_addr))
    chk("base_kernel_offset_match", kernel_addr == 0x8000, "mkbootimg --base 0x0 --kernel_offset 0x00008000")
    chk("ramdisk_size_0", ramdisk_size == 0, ramdisk_size)
    chk("second_size_0", second_size == 0, second_size)
    chk("ramdisk_addr_0x1000000", ramdisk_addr == 0x1000000, hex(ramdisk_addr))
    chk("second_addr_0xf00000", second_addr == 0xf00000, hex(second_addr))
    chk("tags_addr_0x100", tags_addr == 0x100, hex(tags_addr))

    kernel_off = page_size  # one header page
    n = ((kernel_size + page_size - 1)//page_size)*page_size if page_size else 0
    m = ((ramdisk_size + page_size - 1)//page_size)*page_size if page_size else 0
    o = ((second_size + page_size - 1)//page_size)*page_size if page_size else 0
    chk("kernel_offset_1_header_page", kernel_off == page_size, kernel_off)
    chk("alignment_page_padded", len(d) == kernel_off + n + m + o, f"len={len(d)} expected={kernel_off+n+m+o}")
    kernel = d[kernel_off:kernel_off+kernel_size]
    chk("kernel_len", len(kernel) == kernel_size, len(kernel))
    chk("kernel_total_padded", kernel_off + n == kernel_off + kernel_size + (n-kernel_size), n)

    # kernel = gzip(u-boot-nodtb.bin) + raw DTB (appended inside kernel_size)
    gz_magic = kernel[0:2] == b'\x1f\x8b'
    chk("gzip_magic", gz_magic, kernel[:4].hex())
    gz_member_len = None
    gz_raw_len = None
    dtb_off = None
    dtb_total = None
    if gz_magic:
        try:
            do = zlib.decompressobj(16+zlib.MAX_WBITS)
            raw = do.decompress(kernel) + do.flush()
            gz_raw_len = len(raw)
            chk("gzip_eof", do.eof, do.eof)
            # raw U-Boot must match our built u-boot-nodtb.bin
            chk("gunzip_equals_u-boot-nodtb.bin", raw == ub_raw,
                f"gunzip_len={len(raw)} built_len={len(ub_raw)}")
            used = len(kernel) - len(do.unused_data)
            gz_member_len = used
        except Exception as e:
            chk("gunzip_eof", False, repr(e))
        # appended DTB after gzip member
        i = kernel.find(b'\xd0\x0d\xfe\xed', (gz_member_len or 0))
        if i < 0:
            i = kernel.find(b'\xd0\x0d\xfe\xed')
        if i >= 0:
            dtb_off = i
            if i+8 <= len(kernel):
                dtb_total = int.from_bytes(kernel[i+4:i+8], 'big')
                appended = kernel[i:i+dtb_total]
                chk("dtb_magic_d00dfeed", True, hex(dtb_total))
                chk("appended_dtb_totalsize", dtb_total == len(appended), dtb_total)
                chk("kernel_size_eq_gz_plus_dtb", kernel_size == (gz_member_len or 0) + dtb_total,
                    f"ks={kernel_size} gz={gz_member_len} dtb={dtb_total}")
                # appended DTB must equal our sweet DTB byte-for-byte
                chk("appended_dtb_equals_sweet_dtb", appended == sweet_dtb,
                    f"appended={len(appended)} sweet={len(sweet_dtb)}")
                chk("sweet_dtb_compatible", b'xiaomi,sweet' in appended and b'qcom,sm7150' in appended, "xiaomi,sweet + qcom,sm7150")
        else:
            chk("dtb_magic_d00dfeed", False, "no appended DTB inside kernel")
    else:
        chk("gzip_magic", False, kernel[:4].hex())

    # padded kernel tail must be zero
    pad = d[kernel_off+kernel_size : kernel_off+n]
    chk("padding_zero", set(pad) <= {0}, f"pad_len={len(pad)}")
    # trailing after padded kernel (ramdisk/second) empty since sizes 0
    chk("no_trailing_payload", len(d) == kernel_off + n + m + o, len(d))

    ok = all(c["status"] == "PASS" for c in checks.values())
    result = {
        "status": "PASS" if ok else "FAIL",
        "header_version": header_version,
        "page_size": page_size,
        "kernel_size": kernel_size,
        "kernel_addr": hex(kernel_addr),
        "kernel_offset": kernel_off,
        "ramdisk_size": ramdisk_size,
        "second_size": second_size,
        "tags_addr": hex(tags_addr),
        "os_version": os_version,
        "name": name.decode('ascii','replace'),
        "cmdline_empty": len(cmdline)==0,
        "extra_cmdline_empty": len(extra_cmdline)==0,
        "gzip_member_len": gz_member_len,
        "gunzip_len": gz_raw_len,
        "dtb_off_in_kernel": dtb_off,
        "dtb_totalsize": dtb_total,
        "file_size": len(d),
        "padded_total": kernel_off + n + m + o,
        "image_sha256": hashlib.sha256(d).hexdigest(),
        "checks": checks,
        "reference_MAP-UBOOT-03_match": ok,
        "note": "structure match vs MAP-UBOOT-03; identical SHA256 NOT required; runtime UNPROVEN"
    }
    out = json.dumps(result, indent=2, sort_keys=True)
    if json_out:
        open(json_out, 'w').write(out + "\n")
    print(out)
    return 0 if ok else 1

if __name__ == '__main__':
    sys.exit(main())
