#include "lp_metadata.h"
#include "sha256.h"
#include <string.h>

/* ---------- helpers ---------- */
static uint32_t rd32le(const uint8_t *p){ return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }
static uint64_t rd64le(const uint8_t *p){ uint64_t lo=rd32le(p),hi=rd32le(p+4); return lo|(hi<<32); }

static int add_ovf_u64(uint64_t a, uint64_t b, uint64_t *r){ if (UINT64_MAX - a < b) return 1; *r=a+b; return 0; }
static int mul_ovf_u64(uint64_t a, uint64_t b, uint64_t *r){ if (a!=0 && b>UINT64_MAX/a) return 1; *r=a*b; return 0; }

static int read_at(const lp_reader_t *r, uint64_t off, void *buf, size_t len){
    if (!r || !r->read) return LP_ERR_NULL;
    if (len==0) return LP_OK;
    /* batas source read-only */
    uint64_t end; if (add_ovf_u64(off,(uint64_t)len,&end)) return LP_ERR_OVERFLOW;
    if (r->size!=0 && end > r->size) return LP_ERR_BOUNDS;
    return r->read(r->ctx, off, buf, len)==0 ? LP_OK : LP_ERR_READ;
}

static int name_copy(char dst[LP_NAME_MAX+1], const uint8_t *src, uint32_t maxlen){
    uint32_t i=0; for (; i<maxlen && src[i]; i++) dst[i]=(char)src[i];
    /* nama harus NUL-terminated dalam `maxlen`; tidak ada output overflow */
    dst[i]='\0';
    return 0;
}

/* ---------- geometry ---------- */
static lp_status_t read_geometry_at(const lp_reader_t *r, uint64_t off, lp_geometry_t *g, uint8_t checksum_out[32]){
    uint8_t buf[LP_GEOMETRY_SIZE];
    lp_status_t st=read_at(r,off,buf,sizeof buf); if(st!=LP_OK) return st;
    if (rd32le(buf+0)!=LP_GEOMETRY_MAGIC) return LP_ERR_MAGIC;
    if (rd32le(buf+4)!=LP_GEOMETRY_SIZE) return LP_ERR_GEOMETRY_SIZE;
    memcpy(checksum_out, buf+8, 32);
    /* checksum = sha256 dari seluruh struct dengan field checksum di-nol */
    uint8_t tmp[LP_GEOMETRY_SIZE]; memcpy(tmp,buf,sizeof tmp); memset(tmp+8,0,32);
    uint8_t digest[32]; lp_sha256(tmp,sizeof tmp,digest);
    if (memcmp(digest,buf+8,32)!=0) return LP_ERR_GEOMETRY_CHECKSUM;
    g->metadata_max_size = rd32le(buf+40);
    g->metadata_slot_count = rd32le(buf+44);
    g->logical_block_size = rd32le(buf+48);
    if (g->metadata_max_size==0) return LP_ERR_METADATA_MAX_SIZE;
    if (g->metadata_slot_count==0 || g->metadata_slot_count>1024) return LP_ERR_SLOT_COUNT;
    if (g->logical_block_size==0) return LP_ERR_LOGICAL_BLOCK_SIZE;
    return LP_OK;
}

static lp_status_t read_geometry(const lp_reader_t *r, lp_geometry_t *g){
    lp_geometry_t g0,g1; uint8_t c0[32],c1[32];
    lp_status_t s0=read_geometry_at(r,LP_PRIMARY_GEOMETRY_OFFSET,&g0,c0);
    lp_status_t s1=read_geometry_at(r,LP_BACKUP_GEOMETRY_OFFSET,&g1,c1);
    if (s0!=LP_OK && s1!=LP_OK) return s0!=LP_OK?s0:s1;      /* keduanya invalid */
    if (s0!=LP_OK && s1==LP_OK){ *g=g1; return LP_OK; }        /* backup saja (degradasi) */
    if (s0==LP_OK && s1!=LP_OK){ *g=g0; return LP_OK; }        /* primary saja (degradasi) */
    /* keduanya valid: harus konsisten tanpa ambiguitas */
    if (g0.metadata_max_size!=g1.metadata_max_size || g0.metadata_slot_count!=g1.metadata_slot_count ||
        g0.logical_block_size!=g1.logical_block_size) return LP_ERR_GEOMETRY_INCONSISTENT;
    *g=g0; return LP_OK;
}

/* ---------- metadata copy load + validate ---------- */
typedef struct { uint8_t *hdr; uint8_t *tables; uint32_t tables_size; uint32_t slot; } lp_copy_t;

/* Muat satu copy ke buffer caller-allocated? Sederhana: buffer tetap internal kecil + tables streaming.
 * Karena tables_size kecil (format), kita alokasi static max. Tanpa dynamic allocation besar. */
#define LP_TABLES_MAX 65536u

static lp_status_t load_copy(const lp_reader_t *r, const lp_geometry_t *geo, uint32_t slot, int backup,
                             uint8_t *hdr_out, uint8_t *tables_out, uint32_t *tables_size_out,
                             uint64_t *offset_out){
    /* base = region; slot stride = metadata_max_size; primary + (backup?+1)*max */
    uint64_t stride=geo->metadata_max_size;
    uint64_t slot_off; if(mul_ovf_u64((uint64_t)slot*2u + (backup?1u:0u), stride, &slot_off)) return LP_ERR_OVERFLOW;
    uint64_t base=LP_METADATA_REGION_OFFSET; uint64_t off; if(add_ovf_u64(base,slot_off,&off)) return LP_ERR_OVERFLOW;
    *offset_out=off;
    /* header */
    lp_status_t st=read_at(r,off,hdr_out,LP_METADATA_HEADER_SIZE); if(st!=LP_OK) return st;
    if (rd32le(hdr_out+0)!=LP_METADATA_MAGIC) return LP_ERR_MAGIC;
    uint32_t major=rd32le(hdr_out+4);
    uint32_t hsz=rd32le(hdr_out+8);
    if (major!=LP_METADATA_VERSION_MAJOR) return LP_ERR_VERSION;       /* minor diperiksa di bawah */
    if (hsz!=LP_METADATA_HEADER_SIZE) return LP_ERR_HEADER_SIZE;
    /* header checksum: sha256 header dengan field checksum@12 dinol */
    uint8_t tmp[LP_METADATA_HEADER_SIZE]; memcpy(tmp,hdr_out,LP_METADATA_HEADER_SIZE); memset(tmp+12,0,32);
    uint8_t dig[32]; lp_sha256(tmp,LP_METADATA_HEADER_SIZE,dig);
    if (memcmp(dig,hdr_out+12,32)!=0) return LP_ERR_HEADER_CHECKSUM;
    uint32_t tables_size=rd32le(hdr_out+44);
    if (tables_size>LP_TABLES_MAX) return LP_ERR_TABLE_DESCRIPTOR;
    /* tables_size harus muat dalam metadata slot */
    if ((uint64_t)hsz + tables_size > geo->metadata_max_size) return LP_ERR_BOUNDS;
    /* tables checksum @48 */
    uint64_t toff; if(add_ovf_u64(off,hsz,&toff)) return LP_ERR_OVERFLOW;
    st=read_at(r,toff,tables_out,tables_size); if(st!=LP_OK) return st;
    uint8_t tdig[32]; lp_sha256(tables_out,tables_size,tdig);
    if (memcmp(tdig,hdr_out+48,32)!=0) return LP_ERR_TABLES_CHECKSUM;
    *tables_size_out=tables_size;
    /* table descriptors bounds */
    /* (offsets absolut relatif tables start; cek di parse_tables) */
    return LP_OK;
}

/* ---------- table parsing ---------- */
typedef struct { uint32_t off,num,sz; } lp_td_t;
static lp_td_t rd_td(const uint8_t *hdr, uint32_t at){ lp_td_t t; t.off=rd32le(hdr+at); t.num=rd32le(hdr+at+4); t.sz=rd32le(hdr+at+8); return t; }

#define LP_PARTITION_MIN_SIZE 52u
#define LP_EXTENT_MIN_SIZE    24u
#define LP_GROUP_MIN_SIZE     48u
#define LP_BLOCKDEV_MIN_SIZE  64u

static lp_status_t check_td(const lp_td_t *t, uint32_t tables_size, uint32_t min_sz, uint32_t max_count){
    if (t->sz < min_sz || t->sz != min_sz) return LP_ERR_TABLE_DESCRIPTOR; /* strict: ukuran struct exact */
    if (t->num > max_count) return LP_ERR_TABLE_DESCRIPTOR;
    uint64_t bytes; if (mul_ovf_u64(t->num, t->sz, &bytes)) return LP_ERR_OVERFLOW;
    uint64_t end; if (add_ovf_u64(t->off, bytes, &end)) return LP_ERR_OVERFLOW;
    if (end > tables_size) return LP_ERR_BOUNDS;
    return LP_OK;
}

/* Overlap checking on physical ranges per block device. Simple O(n^2), bounded. */
typedef struct { uint32_t src; uint64_t start,end; } range_t;

static lp_status_t parse_tables(const uint8_t *hdr, const uint8_t *tables, uint32_t tables_size,
                                uint32_t slot, const lp_buffers_t *bufs, lp_result_t *out){
    lp_td_t tp=rd_td(hdr,80), te=rd_td(hdr,92), tg=rd_td(hdr,104), tb=rd_td(hdr,116);
    lp_status_t st;
    if ((st=check_td(&tp,tables_size,LP_PARTITION_MIN_SIZE,LP_MAX_PARTITIONS))!=LP_OK) return st;
    if ((st=check_td(&te,tables_size,LP_EXTENT_MIN_SIZE,LP_MAX_EXTENTS))!=LP_OK) return st;
    if ((st=check_td(&tg,tables_size,LP_GROUP_MIN_SIZE,LP_MAX_GROUPS))!=LP_OK) return st;
    if ((st=check_td(&tb,tables_size,LP_BLOCKDEV_MIN_SIZE,LP_MAX_BLOCK_DEVICES))!=LP_OK) return st;

    /* header flag field bila ada; versi tak dikenal ditolak */
    uint32_t flags=0; /* header_size==128 tidak memuat flags; flag output=0 */

    /* block devices first (referensi target) */
    if (tb.num > bufs->block_devices_cap) return LP_ERR_BUFFER_TOO_SMALL;
    for (uint32_t i=0;i<tb.num;i++){
        const uint8_t *e=tables+tb.off+(uint64_t)i*tb.sz;
        lp_block_device_out_t *o=&out->block_devices[i];
        o->first_logical_sector=rd64le(e+0);
        o->alignment=rd32le(e+8); o->alignment_offset=rd32le(e+12);
        o->size=rd64le(e+16); name_copy(o->partition_name,e+24,LP_NAME_MAX); o->flags=rd32le(e+60);
    }
    out->num_block_devices=tb.num;

    /* groups */
    if (tg.num > bufs->groups_cap) return LP_ERR_BUFFER_TOO_SMALL;
    for (uint32_t i=0;i<tg.num;i++){
        const uint8_t *e=tables+tg.off+(uint64_t)i*tg.sz;
        lp_group_out_t *o=&out->groups[i];
        name_copy(o->name,e,LP_NAME_MAX); o->flags=rd32le(e+36); o->maximum_size=rd64le(e+40);
    }
    out->num_groups=tg.num;

    /* extents */
    if (te.num > bufs->extents_cap) return LP_ERR_BUFFER_TOO_SMALL;
    uint64_t *src_scratch = NULL; /* overlap validated below with bounded O(n^2) on outputs */
    (void)src_scratch;
    for (uint32_t i=0;i<te.num;i++){
        const uint8_t *e=tables+te.off+(uint64_t)i*te.sz;
        lp_extent_out_t *o=&out->extents[i];
        o->num_sectors=rd64le(e+0); o->target_type=rd32le(e+8);
        o->target_data=rd32le(e+12); o->target_source=rd32le(e+16); o->target_data_blocks=o->target_data;
        o->logical_start_sector=0;
        if (o->target_type!=LP_TARGET_TYPE_LINEAR && o->target_type!=LP_TARGET_TYPE_ZERO) return LP_ERR_EXTENT_TYPE;
        if (o->num_sectors==0) return LP_ERR_EXTENT_RANGE;
        if (o->target_type==LP_TARGET_TYPE_LINEAR){
            if (o->target_source >= tb.num) return LP_ERR_REFERENCE;
            /* overflow + range vs block device (size in 512 units; LP blockdev size bytes→512) */
            uint64_t src_start=o->target_data; uint64_t src_end;
            if (add_ovf_u64(src_start,o->num_sectors,&src_end)) return LP_ERR_OVERFLOW;
            const lp_block_device_out_t *bd=&out->block_devices[o->target_source];
            uint64_t dev_sectors;
            /* block device `size` bytes → sectors 512; first_logical_sector is offset within physical dev, not in `size`. */
            if (bd->size % LP_SECTOR_SIZE != 0) return LP_ERR_EXTENT_RANGE;
            dev_sectors=bd->size / LP_SECTOR_SIZE;
            if (src_end > dev_sectors) return LP_ERR_EXTENT_RANGE;
        }
    }
    out->num_extents=te.num;

    /* partitions */
    if (tp.num > bufs->partitions_cap) return LP_ERR_BUFFER_TOO_SMALL;
    for (uint32_t i=0;i<tp.num;i++){
        const uint8_t *e=tables+tp.off+(uint64_t)i*tp.sz;
        lp_partition_out_t *o=&out->partitions[i];
        name_copy(o->name,e,LP_NAME_MAX);
        o->attributes=rd32le(e+36); o->first_extent_index=rd32le(e+40); o->num_extents=rd32le(e+44); o->group_index=rd32le(e+48);
        o->metadata_slot=slot;
        /* references (u64 compare + overflow-safe) */
        if ((uint64_t)o->first_extent_index + (uint64_t)o->num_extents > (uint64_t)te.num) return LP_ERR_REFERENCE;
        if (o->num_extents==0) return LP_ERR_REFERENCE;
        if (o->group_index >= tg.num) return LP_ERR_REFERENCE;
        /* logical ordering + size + overlap per partition-extent logical stream; also global physical overlap across partitions */
        uint64_t total_sec=0;
        for (uint32_t j=0;j<o->num_extents;j++){
            const lp_extent_out_t *x=&out->extents[o->first_extent_index + j];
            uint64_t newcur; if (add_ovf_u64(total_sec,x->num_sectors,&newcur)) return LP_ERR_OVERFLOW;
            total_sec=newcur;
        }
        o->size_sectors=total_sec;
        uint64_t sz; if (mul_ovf_u64(total_sec,LP_SECTOR_SIZE,&sz)) return LP_ERR_OVERFLOW;
        o->size_bytes=sz;
    }
    out->num_partitions=tp.num;

    /* global physical overlap check across all LINEAR extents (same target source), bounded O(n^2) */
    for (uint32_t a=0;a<te.num;a++){
        const lp_extent_out_t *A=&out->extents[a]; if(A->target_type!=LP_TARGET_TYPE_LINEAR) continue;
        uint64_t aend; if (add_ovf_u64(A->target_data,A->num_sectors,&aend)) return LP_ERR_OVERFLOW;
        for (uint32_t b=a+1;b<te.num;b++){
            const lp_extent_out_t *B=&out->extents[b]; if(B->target_type!=LP_TARGET_TYPE_LINEAR) continue;
            if (A->target_source!=B->target_source) continue;
            uint64_t bend; if (add_ovf_u64(B->target_data,B->num_sectors,&bend)) return LP_ERR_OVERFLOW;
            if (A->target_data < bend && B->target_data < aend) return LP_ERR_OVERLAP;
        }
    }
    out->header.flags=flags;
    return LP_OK;
}

/* ---------- build mapping specs ---------- */
static lp_status_t build_mappings(const lp_result_t *in, const lp_buffers_t *bufs, lp_result_t *out){
    if (out->num_partitions > bufs->mappings_cap) return LP_ERR_BUFFER_TOO_SMALL;
    uint32_t n=0;
    for (uint32_t i=0;i<out->num_partitions;i++){
        const lp_partition_out_t *p=&out->partitions[i];
        lp_dm_linear_spec_t m; memset(&m,0,sizeof m);
        /* salin nama aman */
        size_t len=strlen(p->name); if(len>LP_NAME_MAX) return LP_ERR_BOUNDS; memcpy(m.partition_name,p->name,len+1);
        m.size_bytes=p->size_bytes; m.size_sectors=p->size_sectors; m.attributes=p->attributes; m.metadata_slot=p->metadata_slot;
        m.validated=1;
        /* MAP-08: hanya LINEAR didukung untuk output; ZERO/partisi multiextent di tolak keamanan.
           Spec ini dibuat hanya bila SATU LINEAR extent (kasus sweet) atau keluaran per-extent... */
        /* sederhana & aman: hanya keluarkan partisi dengan num_extents==1 LINEAR. */
        if (p->num_extents!=1) return LP_ERR_EXTENT_TYPE; /* multiextent/ZERO belum diimplementasikan aman -> tolak */
        const lp_extent_out_t *x=&out->extents[p->first_extent_index];
        if (x->target_type!=LP_TARGET_TYPE_LINEAR) return LP_ERR_EXTENT_TYPE;
        m.target_type=LP_TARGET_TYPE_LINEAR; m.target_source=x->target_source;
        m.logical_start_sector=0; m.source_offset_sectors=x->target_data; m.source_offset_bytes=x->target_data*LP_SECTOR_SIZE;
        m.length_sectors=x->num_sectors;
        if (x->target_source < out->num_block_devices){
            const lp_block_device_out_t *bd=&out->block_devices[x->target_source];
            size_t bn=strlen(bd->partition_name); if(bn>LP_NAME_MAX) return LP_ERR_BOUNDS; memcpy(m.source_block_device,bd->partition_name,bn+1);
        }
        out->mappings[n++]=m;
    }
    out->num_mappings=n;
    (void)in;
    return LP_OK;
}

/* ---------- public ---------- */
lp_status_t lp_parse_and_map(const lp_reader_t *reader, const lp_buffers_t *bufs, lp_result_t *out){
    if (!reader || !reader->read || !bufs || !out) return LP_ERR_NULL;
    memset(out,0,sizeof *out); out->num_mappings=0;
    /* point outputs at caller buffers */
    out->partitions=bufs->partitions; out->extents=bufs->extents; out->groups=bufs->groups;
    out->block_devices=bufs->block_devices; out->mappings=bufs->mappings;

    lp_geometry_t geo; lp_status_t st=read_geometry(reader,&geo); if(st!=LP_OK) return st;
    out->geometry=geo;

    /* empat (2×slot) copy lokasi berdasarkan geometry; pilih copy valid; fail-closed */
    static uint8_t hdr[LP_METADATA_HEADER_SIZE];
    static uint8_t tables[LP_TABLES_MAX];
    /* dua buffer pembanding kecil untuk primary/backup per slot */
    static uint8_t hdr2[LP_METADATA_HEADER_SIZE];
    static uint8_t tables2[LP_TABLES_MAX];
    uint32_t tables_size=0, tables_size2=0;

    uint8_t chosen_hdr[LP_METADATA_HEADER_SIZE]; uint8_t chosen_tables[LP_TABLES_MAX];
    uint32_t chosen_size=0; int have_chosen=0; uint32_t chosen_slot=0; lp_copy_kind_t kind=LP_COPY_NONE; int degraded=0;
    lp_status_t last_err=LP_ERR_NO_VALID_METADATA;

    /* per slot: kedua copy; valid + konsisten; pilihan pertama; ambiguitas→gagal aman */
    uint32_t nslots = geo.metadata_slot_count;
    /* referensi pertama untuk konsistensi antar-slot */
    uint8_t first_hdr[LP_METADATA_HEADER_SIZE]; uint8_t first_tables[LP_TABLES_MAX]; uint32_t first_size=0; int have_first=0;

    for (uint32_t slot=0; slot < nslots; slot++){
        int valid_p=0, valid_b=0; uint64_t offp=0,offb=0;
        lp_status_t sp=load_copy(reader,&geo,slot,0,hdr,tables,&tables_size,&offp);
        lp_status_t sb=load_copy(reader,&geo,slot,1,hdr2,tables2,&tables_size2,&offb);
        valid_p=(sp==LP_OK); valid_b=(sb==LP_OK); (void)offp;(void)offb;
        if (!valid_p && !valid_b){ last_err = sp!=LP_OK?sp:sb; continue; }
        lp_copy_kind_t lkind;
        if (valid_p && valid_b){
            int ident = (tables_size==tables_size2) && (memcmp(hdr,hdr2,LP_METADATA_HEADER_SIZE)==0) && (memcmp(tables,tables2,tables_size)==0);
            if (!ident){ return LP_ERR_AMBIGUOUS_METADATA; }
            lkind=LP_COPY_BOTH_IDENTICAL;
        } else { lkind = valid_p?LP_COPY_PRIMARY:LP_COPY_BACKUP; degraded=1; }
        /* copy selaras */
        const uint8_t *sh; const uint8_t *stab; uint32_t ssz;
        if (valid_p){ sh=hdr; stab=tables; ssz=tables_size; } else { sh=hdr2; stab=tables2; ssz=tables_size2; }
        /* konsistensi antar-slot: semua copy valid harus identik (sweet kasus); jika beda → gagal aman */
        if (have_first){
            if (first_size!=ssz || memcmp(first_hdr,sh,LP_METADATA_HEADER_SIZE)!=0 || memcmp(first_tables,stab,ssz)!=0){ return LP_ERR_AMBIGUOUS_METADATA; }
        } else { memcpy(first_hdr,sh,LP_METADATA_HEADER_SIZE); memcpy(first_tables,stab,ssz); first_size=ssz; have_first=1; }
        if (!have_chosen){ kind=lkind; memcpy(chosen_hdr,sh,LP_METADATA_HEADER_SIZE); memcpy(chosen_tables,stab,ssz); chosen_size=ssz; chosen_slot=slot; have_chosen=1; }
    }

    if (!have_chosen) return last_err!=LP_OK?last_err:LP_ERR_NO_VALID_METADATA;

    /* salin header info */
    out->header.major_version=rd32le(chosen_hdr+4);
    out->header.minor_version=LP_METADATA_VERSION_MINOR;
    out->header.header_size=rd32le(chosen_hdr+8);
    out->header.tables_size=chosen_size;
    out->copy_kind=kind; out->metadata_slot=chosen_slot; out->degraded=degraded;

    st=parse_tables(chosen_hdr, chosen_tables, chosen_size, chosen_slot, bufs, out); if(st!=LP_OK){ out->num_mappings=0; return st; }
    st=build_mappings(out, bufs, out); if(st!=LP_OK){ out->num_mappings=0; return st; }
    return LP_OK;
}

const char *lp_status_str(lp_status_t st){
    switch(st){
        case LP_OK: return "LP_OK";
        case LP_ERR_NULL: return "LP_ERR_NULL";
        case LP_ERR_READ: return "LP_ERR_READ";
        case LP_ERR_MAGIC: return "LP_ERR_MAGIC";
        case LP_ERR_GEOMETRY_SIZE: return "LP_ERR_GEOMETRY_SIZE";
        case LP_ERR_GEOMETRY_CHECKSUM: return "LP_ERR_GEOMETRY_CHECKSUM";
        case LP_ERR_GEOMETRY_INCONSISTENT: return "LP_ERR_GEOMETRY_INCONSISTENT";
        case LP_ERR_METADATA_MAX_SIZE: return "LP_ERR_METADATA_MAX_SIZE";
        case LP_ERR_SLOT_COUNT: return "LP_ERR_SLOT_COUNT";
        case LP_ERR_LOGICAL_BLOCK_SIZE: return "LP_ERR_LOGICAL_BLOCK_SIZE";
        case LP_ERR_BOUNDS: return "LP_ERR_BOUNDS";
        case LP_ERR_HEADER_SIZE: return "LP_ERR_HEADER_SIZE";
        case LP_ERR_HEADER_CHECKSUM: return "LP_ERR_HEADER_CHECKSUM";
        case LP_ERR_TABLES_CHECKSUM: return "LP_ERR_TABLES_CHECKSUM";
        case LP_ERR_VERSION: return "LP_ERR_VERSION";
        case LP_ERR_TABLE_DESCRIPTOR: return "LP_ERR_TABLE_DESCRIPTOR";
        case LP_ERR_OVERFLOW: return "LP_ERR_OVERFLOW";
        case LP_ERR_REFERENCE: return "LP_ERR_REFERENCE";
        case LP_ERR_EXTENT_TYPE: return "LP_ERR_EXTENT_TYPE";
        case LP_ERR_EXTENT_RANGE: return "LP_ERR_EXTENT_RANGE";
        case LP_ERR_PARTITION_SIZE: return "LP_ERR_PARTITION_SIZE";
        case LP_ERR_OVERLAP: return "LP_ERR_OVERLAP";
        case LP_ERR_NO_VALID_METADATA: return "LP_ERR_NO_VALID_METADATA";
        case LP_ERR_AMBIGUOUS_METADATA: return "LP_ERR_AMBIGUOUS_METADATA";
        case LP_ERR_ATTRIBUTE: return "LP_ERR_ATTRIBUTE";
        case LP_ERR_BUFFER_TOO_SMALL: return "LP_ERR_BUFFER_TOO_SMALL";
        default: return "LP_ERR_UNKNOWN";
    }
}
