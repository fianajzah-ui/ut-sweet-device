/* MAP-09 offline test harness. Host-native. Synthetic fixture berdasar MAP-06B (LP Metadata 10.0 sweet).
 * Bukan production. Tidak mengakses block device; tidak menyentuh Device Mapper; tidak memakai Halium/liblp. */
#include "../lp_metadata.h"
#include "../sha256.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

/* ---------- SHA-256 known vectors (independen) ---------- */
static int test_sha256_vectors(void){
    struct { const char *msg; size_t len; const char *hex; } v[] = {
        {"",0,"e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
        {"abc",3,"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"},
        {"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",56,"248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"},
    };
    uint8_t d[32]; char hex[65];
    for (unsigned i=0;i<3;i++){ lp_sha256((const uint8_t*)v[i].msg, v[i].len, d); for(int j=0;j<32;j++) sprintf(hex+2*j,"%02x",d[j]); hex[64]=0;
        if (strcmp(hex,v[i].hex)!=0){ printf("FAIL sha256 vec %u got %s\n",i,hex); return 1; } }
    /* 1,000,000 'a' */
    uint8_t *buf=(uint8_t*)malloc(1000000); memset(buf,'a',1000000); lp_sha256(buf,1000000,d); free(buf);
    for(int j=0;j<32;j++) sprintf(hex+2*j,"%02x",d[j]); hex[64]=0;
    if (strcmp(hex,"cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0")!=0){ printf("FAIL sha256 1Ma %s\n",hex); return 1; }
    return 0;
}

/* ---------- fixture ---------- */
#define SRC_CAP (1024u*1024u)
static uint8_t g_src[SRC_CAP];
static size_t g_src_len;

static void put32(uint8_t *p, uint32_t v){ p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24; }
static void put64(uint8_t *p, uint64_t v){ put32(p,(uint32_t)v); put32(p+4,(uint32_t)(v>>32)); }

static void put_name(uint8_t *p, const char *s){ size_t n=strlen(s); if(n>36)n=36; memcpy(p,s,n); if(n<36) memset(p+n,0,36-n); }

/* partitions/extents matching MAP-06B sweet */
typedef struct { const char *name; uint32_t num_sec; uint32_t tdata; uint64_t bytes; } part_t;
static const part_t PARTS[6]={
    {"odm",2912,2048,1490944},
    {"product",8729256,6144,4469379072ULL},
    {"system",2558936,8736768,1310175232ULL},
    {"system_ext",1575856,11296768,806838272},
    {"vendor",2922856,12873728,1496502272ULL},
    {"mi_ext",552,15798272,282624},
};

static void checksum32(uint8_t *struct_base, size_t struct_size, size_t cksum_off){
    uint8_t tmp[256]; memcpy(tmp,struct_base,struct_size); memset(tmp+cksum_off,0,32);
    lp_sha256(tmp,struct_size,struct_base+cksum_off);
}

/* build a valid synthetic LP10 source; returns total size; mutate called before rechecksum (can be NULL) */
typedef void (*mut_fn)(uint8_t *src, size_t len, void *arg);
static size_t build_src(mut_fn mut, void *arg){
    memset(g_src,0,SRC_CAP);
    /* geometry @4096 & 8192 */
    for (int g=0; g<2; g++){
        uint8_t *geo=g_src + (g==0?4096:8192);
        put32(geo+0,0x616c4467u); put32(geo+4,52);
        put32(geo+40,65536); put32(geo+44,2); put32(geo+48,4096);
    }
    /* metadata region base 12288; slot stride 65536; slot0/1 + backups */
    const uint32_t tsz=616;
    uint8_t tables[616]; memset(tables,0,tsz);
    /* partitions */
    for (int i=0;i<6;i++){ uint8_t *e=tables+0+i*52; put_name(e,PARTS[i].name); put32(e+36,1); put32(e+40,i); put32(e+44,1); put32(e+48,1); }
    /* extents */
    for (int i=0;i<6;i++){ uint8_t *e=tables+312+i*24; put64(e+0,PARTS[i].num_sec); put32(e+8,0); put32(e+12,PARTS[i].tdata); put32(e+16,0); }
    /* groups */
    put_name(tables+456+0*48,"default"); put32(tables+456+0*48+36,0); put64(tables+456+0*48+40,0);
    uint8_t *q=tables+456+1*48; put_name(q,"qti_dynamic_partitions"); put32(q+36,0); put64(q+40,9122611200ULL);
    /* block device */
    uint8_t *bd=tables+552; put64(bd+0,2048); put32(bd+8,1048576); put32(bd+12,0); put64(bd+16,9126805504ULL); put_name(bd+24,"super"); put32(bd+60,0);

    size_t total = 12288 + 4ull*65536 + 64;
    if (total > SRC_CAP) return 0;
    for (int slot=0; slot<2; slot++){
        for (int b=0; b<2; b++){
            uint8_t *hdr=g_src + 12288 + (size_t)(slot*2 + b)*65536;
            uint8_t *tb = hdr + 128;
            memcpy(tb, tables, tsz);
            put32(hdr+0,0x414c5030u); put32(hdr+4,10); put32(hdr+8,128);
            put32(hdr+44,tsz);
            /* table descriptors */
            put32(hdr+80,0);put32(hdr+84,6);put32(hdr+88,52);      /* partitions */
            put32(hdr+92,312);put32(hdr+96,6);put32(hdr+100,24);   /* extents */
            put32(hdr+104,456);put32(hdr+108,2);put32(hdr+112,48); /* groups */
            put32(hdr+116,552);put32(hdr+120,1);put32(hdr+124,64); /* block devices */
            /* tables checksum */
            lp_sha256(tb,tsz,hdr+48);
            /* header checksum (field@12 zeroed) */
            checksum32(hdr,128,12);
        }
    }
    /* geometry checksums */
    checksum32(g_src+4096,52,8); checksum32(g_src+8192,52,8);
    g_src_len=total;
    if (mut) mut(g_src,total,arg);
    return total;
}

/* re-checksum tables in ALL copies after mutation of a table entry in copy0 then copy tables to others */
static void propagate_and_recheck(void){
    uint8_t *h0=g_src+12288; uint8_t t[616]; memcpy(t,h0+128,616);
    uint8_t hdr[128]; memcpy(hdr,h0,128);
    for (int c=1;c<4;c++){ uint8_t *h=g_src+12288+(size_t)c*65536; memcpy(h,hdr,128); memcpy(h+128,t,616); lp_sha256(h+128,616,h+48); checksum32(h,128,12); }
    lp_sha256(h0+128,616,h0+48); checksum32(h0,128,12);
}

/* ---------- reader ---------- */
static int mem_read(void *ctx, uint64_t off, void *buf, size_t len){
    uint8_t **base=(uint8_t**)ctx; (void)base;
    memcpy(buf, g_src + off, len); return 0;
}

/* ---------- test infra ---------- */
static int g_fail=0, g_pass=0;
#define CHECK(cond, name) do{ if(cond){g_pass++;} else {g_fail++; printf("FAIL %s\n", name);} }while(0)

static lp_partition_out_t g_parts[LP_MAX_PARTITIONS];
static lp_extent_out_t g_exts[LP_MAX_EXTENTS];
static lp_group_out_t g_groups[LP_MAX_GROUPS];
static lp_block_device_out_t g_bdevs[LP_MAX_BLOCK_DEVICES];
static lp_dm_linear_spec_t g_maps[LP_MAX_PARTITIONS];

static lp_status_t run_parse(lp_result_t *out){
    memset(out,0,sizeof *out);
    lp_reader_t r; r.read=mem_read; r.ctx=g_src; r.size=g_src_len;
    lp_buffers_t b; memset(&b,0,sizeof b);
    b.partitions=g_parts; b.partitions_cap=LP_MAX_PARTITIONS;
    b.extents=g_exts; b.extents_cap=LP_MAX_EXTENTS;
    b.groups=g_groups; b.groups_cap=LP_MAX_GROUPS;
    b.block_devices=g_bdevs; b.block_devices_cap=LP_MAX_BLOCK_DEVICES;
    b.mappings=g_maps; b.mappings_cap=LP_MAX_PARTITIONS;
    return lp_parse_and_map(&r,&b,out);
}

/* expected from MAP-06B (start sector + length sector 512) */
static const uint32_t E_START[6]={2048,6144,8736768,11296768,12873728,15798272};
static const uint32_t E_LEN[6]={2912,8729256,2558936,1575856,2922856,552};
static const uint64_t E_BYTES[6]={1490944,4469379072ULL,1310175232ULL,806838272,1496502272ULL,282624};
static const char *E_NAMES[6]={"odm","product","system","system_ext","vendor","mi_ext"};

/* ---------- mutations ---------- */
static void mut_bad_geo_magic(uint8_t *s,size_t l,void*a){(void)l;(void)a; put32(s+4096,0); put32(s+8192,0); }
static void mut_geo_cksum(uint8_t *s,size_t l,void*a){(void)l;(void)a; s[4096+8]^=1; s[8192+8]^=1; }
static void mut_geo_differ(uint8_t *s,size_t l,void*a){(void)l;(void)a; put32(s+8192+40,32768); checksum32(s+8192,52,8); }
static void mut_geo_maxsize0(uint8_t *s,size_t l,void*a){(void)l;(void)a; put32(s+4096+40,0);put32(s+8192+40,0);checksum32(s+4096,52,8);checksum32(s+8192,52,8); }
static void mut_geo_slot0(uint8_t *s,size_t l,void*a){(void)l;(void)a; put32(s+4096+44,0);put32(s+8192+44,0);checksum32(s+4096,52,8);checksum32(s+8192,52,8); }
static void mut_geo_slot_huge(uint8_t *s,size_t l,void*a){(void)l;(void)a; put32(s+4096+44,100000);put32(s+8192+44,100000);checksum32(s+4096,52,8);checksum32(s+8192,52,8); }
static void mut_geo_lbs0(uint8_t *s,size_t l,void*a){(void)l;(void)a; put32(s+4096+48,0);put32(s+8192+48,0);checksum32(s+4096,52,8);checksum32(s+8192,52,8); }
static void mut_geo_structsize(uint8_t *s,size_t l,void*a){(void)l;(void)a; put32(s+4096+4,53);put32(s+8192+4,53);checksum32(s+4096,52,8);checksum32(s+8192,52,8); }
/* kill primary geometry entirely */
static void mut_geo_kill_primary(uint8_t *s,size_t l,void*a){(void)l;(void)a; memset(s+4096,0,52); }
/* kill backup geometry */
static void mut_geo_kill_backup(uint8_t *s,size_t l,void*a){(void)l;(void)a; memset(s+8192,0,52); }

/* metadata magic (semua copy) */
static void mut_hdr_magic(uint8_t *s,size_t l,void*a){(void)l;(void)a; for(int c=0;c<4;c++) put32(s+12288+(size_t)c*65536,0); }
/* header checksum (semua copy) */
static void mut_hdr_cksum(uint8_t *s,size_t l,void*a){(void)l;(void)a; for(int c=0;c<4;c++) s[12288+(size_t)c*65536+12]^=1; }
/* tables checksum (semua copy) */
static void mut_tables_cksum(uint8_t *s,size_t l,void*a){(void)l;(void)a; for(int c=0;c<4;c++) s[12288+(size_t)c*65536+128]^=1; }
/* version */
static void mut_version(uint8_t *s,size_t l,void*a){(void)l;(void)a; put32(s+12288+4,9); for(int c=0;c<4;c++){uint8_t*h=s+12288+(size_t)c*65536;put32(h+4,9);checksum32(h,128,12);} }

/* copy tests: invalidate one copy */
static void mut_copy_invalid(uint8_t *s,size_t l,void*a){ int idx=(int)(intptr_t)a; (void)l; s[12288+(size_t)idx*65536 + 12]^=1; } /* break header checksum */
/* across-slot differ */
static void mut_slot1_differ(uint8_t *s,size_t l,void*a){(void)l;(void)a; uint8_t *h=s+12288+2*65536; put_name(h+128+0+0, "odmX"); lp_sha256(h+128,616,h+48); checksum32(h,128,12); uint8_t*hb=s+12288+3*65536; memcpy(hb+128,h+128,616); lp_sha256(hb+128,616,hb+48); checksum32(hb,128,12); }
/* table mutations + propagate + recheck (need copies identical after recheck) */

/* Since propagate_and_recheck needs post-mutation access, do mutation tests manually below. */

int main(void){
    lp_result_t out;

    /* SHA-256 vectors */
    CHECK(test_sha256_vectors()==0, "sha256_known_vectors");

    /* GOLDEN synthetic reference (MAP-06B) */
    build_src(NULL,NULL);
    { lp_status_t st=run_parse(&out); CHECK(st==LP_OK, lp_status_str(st));
      CHECK(out.num_partitions==6,"num_partitions==6");
      CHECK(out.num_extents==6,"num_extents==6");
      CHECK(out.num_groups==2,"num_groups==2");
      CHECK(out.num_block_devices==1,"num_block_devices==1");
      CHECK(out.num_mappings==6,"num_mappings==6");
      CHECK(out.geometry.metadata_max_size==65536,"metadata_max_size");
      CHECK(out.geometry.metadata_slot_count==2,"metadata_slot_count==2");
      CHECK(out.geometry.logical_block_size==4096,"logical_block_size==4096");
      CHECK(out.header.major_version==10 && out.header.minor_version==0,"version 10.0");
      CHECK(out.header.header_size==128 && out.header.tables_size==616,"header128 tables616");
      CHECK(out.copy_kind==LP_COPY_BOTH_IDENTICAL,"4 identical copies kind");
      CHECK(out.degraded==0,"not degraded");
      CHECK(strcmp(out.block_devices[0].partition_name,"super")==0,"blockdev super");
      CHECK(out.block_devices[0].first_logical_sector==2048,"first_logical_sector 2048");
      CHECK(out.block_devices[0].alignment==1048576,"alignment 1MiB");
      CHECK(out.block_devices[0].size==9126805504ULL,"super size");
      CHECK(strcmp(out.groups[1].name,"qti_dynamic_partitions")==0,"group name");
      CHECK(out.groups[1].maximum_size==9122611200ULL,"group max");
      for (int i=0;i<6;i++){
          CHECK(strcmp(out.mappings[i].partition_name,E_NAMES[i])==0,"name");
          CHECK(out.mappings[i].size_bytes==E_BYTES[i],"size_bytes");
          CHECK(out.mappings[i].size_sectors==E_LEN[i],"size_sectors");
          CHECK(out.mappings[i].source_offset_sectors==E_START[i],"start");
          CHECK(out.mappings[i].length_sectors==E_LEN[i],"length");
          CHECK(out.mappings[i].target_type==0,"linear");
          CHECK(out.mappings[i].source_offset_bytes==(uint64_t)E_START[i]*512ULL,"offset bytes");
          CHECK(strcmp(out.mappings[i].source_block_device,"super")==0,"source super");
          CHECK(out.mappings[i].attributes==1,"readonly");
          CHECK(out.mappings[i].validated==1,"validated");
          CHECK(out.partitions[i].size_bytes==E_BYTES[i],"part size");
      }
    }

    /* geometry tests */
    #define GT(mut, name, expect) do{ build_src(mut,NULL); lp_status_t st=run_parse(&out); if(st!=(expect)) printf("DBG %s got %s\n",name,lp_status_str(st)); CHECK(st==(expect), name); if(st!=LP_OK) CHECK(out.num_mappings==0, name " no-partial"); }while(0)
    GT(mut_bad_geo_magic,"geo_magic",LP_ERR_MAGIC);
    GT(mut_geo_cksum,"geo_checksum",LP_ERR_GEOMETRY_CHECKSUM);
    GT(mut_geo_differ,"geo_differ",LP_ERR_GEOMETRY_INCONSISTENT);
    GT(mut_geo_maxsize0,"geo_maxsize0",LP_ERR_METADATA_MAX_SIZE);
    GT(mut_geo_slot0,"geo_slot0",LP_ERR_SLOT_COUNT);
    GT(mut_geo_slot_huge,"geo_slot_huge",LP_ERR_SLOT_COUNT);
    GT(mut_geo_lbs0,"geo_lbs0",LP_ERR_LOGICAL_BLOCK_SIZE);
    GT(mut_geo_structsize,"geo_structsize",LP_ERR_GEOMETRY_SIZE);
    GT(mut_geo_kill_primary,"geo_backup_only",LP_OK); /* backup saja valid */
    GT(mut_geo_kill_backup,"geo_primary_only",LP_OK);

    /* both geometry invalid */
    { build_src(NULL,NULL); memset(g_src+4096,0,52); memset(g_src+8192,0,52); lp_status_t st=run_parse(&out); CHECK(st!=LP_OK && out.num_mappings==0,"geo both invalid"); }

    /* metadata copy tests */
    GT(mut_hdr_magic,"hdr_magic",LP_ERR_MAGIC);
    GT(mut_hdr_cksum,"hdr_checksum",LP_ERR_HEADER_CHECKSUM);
    GT(mut_tables_cksum,"tables_checksum",LP_ERR_TABLES_CHECKSUM);
    GT(mut_version,"version9",LP_ERR_VERSION);
    GT(mut_slot1_differ,"slot1_differ",LP_ERR_AMBIGUOUS_METADATA);

    /* single copy invalid → degraded OK (copy selection) */
    { build_src(mut_copy_invalid,(void*)(intptr_t)0); lp_status_t st=run_parse(&out); CHECK(st==LP_OK && out.degraded==1 && out.copy_kind==LP_COPY_BACKUP,"one copy invalid degraded"); }
    { build_src(mut_copy_invalid,(void*)(intptr_t)1); lp_status_t st=run_parse(&out); CHECK(st==LP_OK && out.degraded==1 && out.copy_kind==LP_COPY_PRIMARY,"backup invalid degraded"); }
    /* seluruh copies invalid */
    { build_src(NULL,NULL); memset(g_src+12288,0,4*65536); lp_status_t st=run_parse(&out); CHECK(st!=LP_OK && out.num_mappings==0,"all copies invalid"); }

    /* table parsing tests (mutate header table-descriptors or table entries in copy0 + propagate + recheck) */
    #define TM(body, name, expect) do{ build_src(NULL,NULL); uint8_t *h0=g_src+12288; uint8_t *tb=h0+128; (void)tb; body; propagate_and_recheck(); lp_status_t st=run_parse(&out); if(st!=(expect)) printf("DBG %s got %s\n",name,lp_status_str(st)); CHECK(st==(expect), name); if((expect)!=LP_OK) CHECK(out.num_mappings==0, name " no-partial"); }while(0)
    TM(put32(h0+84,99),"part_count_oob",LP_ERR_BOUNDS);      /* partitions.num_entries */
    TM(put32(h0+88,99),"part_entrysize",LP_ERR_TABLE_DESCRIPTOR);      /* partitions.entry_size */
    TM(put32(h0+80,99999),"part_off_oob",LP_ERR_BOUNDS);               /* partitions.offset */
    TM(put32(h0+96,99),"ext_count_oob",LP_ERR_BOUNDS);       /* extents.num_entries */
    TM(put32(h0+100,99),"ext_entrysize",LP_ERR_TABLE_DESCRIPTOR);      /* extents.entry_size */
    TM(put32(h0+108,99),"group_count_oob",LP_ERR_TABLE_DESCRIPTOR);    /* groups.num_entries */
    TM(put32(h0+120,99),"bdev_count_oob",LP_ERR_TABLE_DESCRIPTOR);     /* blockdev.num_entries */
    TM(put32(h0+124,99),"bdev_entrysize",LP_ERR_TABLE_DESCRIPTOR);     /* blockdev.entry_size */
    TM(put32(h0+104+4,99999),"group_off_oob",LP_ERR_TABLE_DESCRIPTOR);           /* groups.offset */
    /* invalid references (in tables; propagated + rechecked) */
    TM(put32(tb+312+16,5),"extent_tsrc_invalid",LP_ERR_REFERENCE);
    TM(put32(tb+0+40,99),"extent_ref_invalid",LP_ERR_REFERENCE);
    TM(put32(tb+0+48,99),"group_ref_invalid",LP_ERR_REFERENCE);
    TM(put32(tb+0+44,0),"num_extents_zero",LP_ERR_REFERENCE);
    /* extent type */
    TM(put32(tb+312+8,1),"zero_extent_rejected",LP_ERR_EXTENT_TYPE);
    TM(put32(tb+312+8,99),"unsupported_extent",LP_ERR_EXTENT_TYPE);
    /* extent range OOB */
    TM(put64(tb+312+0,100000000ULL),"extent_range_oob",LP_ERR_EXTENT_RANGE);
    TM(put64(tb+312+0,0xFFFFFFFFFFFFFFFFULL),"sector_overflow",LP_ERR_OVERFLOW);
    TM(put32(tb+312+12,0xFFFFFF00u),"tdata_overflow",LP_ERR_EXTENT_RANGE);
    /* overlap: move product start to overlap odm */
    TM(put32(tb+312+24+12,2048),"overlap",LP_ERR_OVERLAP);
    /* name safety */
    TM(memset(tb+0,0x41,36),"name_bounded",LP_OK);

    /* multi-extent partition → rejected safe */
    { build_src(NULL,NULL); uint8_t *tb=g_src+12288+128; put32(tb+0+44,2); /* odm num_extents=2 */ propagate_and_recheck(); lp_status_t st=run_parse(&out); CHECK(st==LP_ERR_EXTENT_TYPE,"multiextent_rejected"); CHECK(out.num_mappings==0,"multi no-partial"); }

    /* truncated input */
    { build_src(NULL,NULL); g_src_len=100; lp_status_t st=run_parse(&out); CHECK(st!=LP_OK && out.num_mappings==0,"truncated"); }

    printf("PASS=%d FAIL=%d\n", g_pass, g_fail);
    return g_fail?1:0;
}
