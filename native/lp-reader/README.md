# `native/lp-reader` — Native Read-Only LP Metadata Reader (MAP-12, C99, NO HALIUM)

READ-ONLY. Connects **MAP-11 block discovery → MAP-08 LP parser**. Reads bounded byte ranges at explicit offsets; **no full super read; no 9.1GB copy; no block device opened/read; no `/dev/block`; no `dd`; no write; no mount; no DM; no `dmsetup`; no `liblp`/`libdevmapper`; no Android; no Halium; no repair; no fallback.** `native/block-discovery/`,`native/lp-parser/`,`native/lp-parser/integration/` **unchanged**; `lp_reader_t`/`lp_read_fn`/`lp_buffers_t`/`lp_parse_and_map` read from source; **not redefined.**

## Files
`lp_reader.h`,`lp_reader.c`,`README.md`,`test/test_lp_reader.c`.

## Reader interface
`lpr_t{raw_read,ctx,size,max_eintr_retries}`,`lpr_raw_read_fn(ctx,offset,buf,len)->n|LPR_EINTR(-2)|LPR_RAW_ERR(-1)`. `lpr_read_at()`; `lpr_lp_read` (`lp_read_fn`-compatible `int(void*,uint64_t,void*,size_t)`→0 ok/1 err); `lpr_make_lp_reader(lpr_t*, lp_reader_t*)`. **No shared file offset; no write API; no fallback.** `lp_reader_t{read,ctx,size}` produced; `lp_parse_and_map` callable unchanged.

## Read-only guarantees & bounds
- len==0→OK no-op; NULL buf→err; invalid source→err; **partial reads loop to complete; short read→`LPR_ERR_SHORT_READ`; EOF→`LPR_ERR_EOF`/`SHORT_READ`; never partial-as-success.**
- **`EINTR`→retry** (max `max_eintr_retries`, default100, else `LPR_ERR_EINTR_RETRY_EXCEEDED`); **`LPR_RAW_ERR`→`LPR_ERR_IO`; no ignore I/O; no write.**
- offset negative impossible (uint64); `offset>size`/`offset+len>size`→`LPR_ERR_BOUNDS`; **`UINT64_MAX` overflow→`LPR_ERR_OVERFLOW`; `offset+got` checked; backend overrun→`LPR_ERR_IO`.** `size` bound checked.
- `LPR_ERR_*`: `OK,NULL,SOURCE,IO,PERMISSION,EINTR_RETRY_EXCEEDED,SHORT_READ,EOF,BOUNDS,OFFSET,OVERFLOW,LEN_ZERO,BUFFER,NOT_REGULAR,WRITE_DENIED`.

## Backends
- **test `lpr_mem_raw_read`** synthetic in-memory. **test `lpr_file_open_ro_regular`+`lpr_file_raw_read`**: **regular file only** (`O_RDONLY`,`S_ISREG`,not block,no `O_CREAT`,no write,**POSIX `pread` no shared offset; `EINTR`; `EOF`; partial**; not whole read; not claiming regular fixture=block device). `lpr_file_close`. **test `lpr_script_raw_read`** scripted `EINTR`/short/IO.
- **produksi:** **not opened in MAP-12.** Sumber nantinya **device node already verified by MAP-11 `bd_candidate_t`** (block,major/minor match) opened **O_RDONLY** separately; `lp_read_fn` plugs in; **no block backend implemented here; no open block in MAP-12; no silent fallback; no `mknod`.** `src identifier`.

## LP regions
`lp_reader_t` supports reading **geometry primary@4096+backup@8192; metadata slot copies; header; tables** at offsets used by MAP-08; **not necessarily contiguous; bounded-range; no whole `super`.** Offsets/size from parser/format (MAP-06B not re-audited).

## Adapter MAP-11↔MAP-08
`bd_candidate_t` (verified `super`,major/minor,devnode,size) → next read-only verify → `lpr_t`/`lpr_make_lp_reader` → `lp_parse_and_map`. **Separate adapter; not merging discovery+reader; not modifying MAP-11/MAP-08; no auto `lp_parse_and_map` in MAP-11; no DM.**

## Testing (MAP-12 separate; **synthetic regular-file**; NOT physical/runtime; MAP-09 160/160 retained; MAP-11 64/64 retained)
`clang -std=c99 -Wall -Wextra -fsanitize=address,undefined -g native/lp-reader/lp_reader.c native/lp-reader/test/test_lp_reader.c native/lp-parser/lp_metadata.c native/lp-parser/sha256.c` → **PASS=39 FAIL=0** + **parser integration `LP_OK`,6+6,synthetic LP10** + geometry primary/backup + 4 copies + tables. **NOT** Redmi test. No external dep; no download. scratch fixture outside repo removed. ARM64 scratch optional.

## Not implemented
no block backend; no DM; no `UTROOT`; no runtime; no production initramfs; `boot-current` AVB separate. no commit/push.
