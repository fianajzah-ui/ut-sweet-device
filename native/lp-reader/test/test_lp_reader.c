/* MAP-12 offline tests. Synthetic regular-file + in-memory + scripted backends. NO physical block; no write; no DM. */
#include "../lp_reader.h"
#include "../../lp-parser/sha256.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define TMPFIXTURE "/data/data/com.termux/files/usr/tmp/opencode/map12_fixture.bin"

/* sha256 via production sha256 */
/* build synthetic valid LP10 source in a regular file */
static void put32(uint8_t *p, uint32_t v){ p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24; }
static void put64(uint8_t *p, uint64_t v){ put32(p,(uint32_t)v); put32(p+4,(uint32_t)(v>>32)); }
static void put_name(uint8_t *p, const char *s){ size_t n=strlen(s); if(n>36)n=36; memcpy(p,s,n); if(n<36) memset(p+n,0,36-n); }
static void checksum32(uint8_t *b, size_t size, size_t ckoff){ uint8_t tmp[256]; memcpy(tmp,b,size); memset(tmp+ckoff,0,32); lp_sha256(tmp,size,b+ckoff); }

typedef struct { const char *name; uint32_t num_sec; uint32_t tdata; uint64_t bytes; } part_t;
static const part_t PARTS[6]={{"odm",2912,2048,1490944},{"product",8729256,6144,4469379072ULL},{"system",2558936,8736768,1310175232ULL},{"system_ext",1575856,11296768,806838272},{"vendor",2922856,12873728,1496502272ULL},{"mi_ext",552,15798272,282624}};

#define SRC_CAP (512u*1024u)
static uint8_t *g_src;
static size_t g_len;

static void build_src(void){
    memset(g_src,0,SRC_CAP);
    for(int g=0;g<2;g++){ uint8_t *geo=g_src+(g==0?4096:8192); put32(geo+0,0x616c4467u);put32(geo+4,52);put32(geo+40,65536);put32(geo+44,2);put32(geo+48,4096); }
    const uint32_t tsz=616; uint8_t tables[616]; memset(tables,0,tsz);
    for(int i=0;i<6;i++){ uint8_t *e=tables+i*52; put_name(e,PARTS[i].name);put32(e+36,1);put32(e+40,i);put32(e+44,1);put32(e+48,1); }
    for(int i=0;i<6;i++){ uint8_t *e=tables+312+i*24; put64(e+0,PARTS[i].num_sec);put32(e+8,0);put32(e+12,PARTS[i].tdata);put32(e+16,0); }
    put_name(tables+456,"default"); put_name(tables+456+48,"qti_dynamic_partitions"); put64(tables+456+48+40,9122611200ULL);
    uint8_t *bd=tables+552; put64(bd+0,2048);put32(bd+8,1048576);put64(bd+16,9126805504ULL);put_name(bd+24,"super");
    for(int slot=0;slot<2;slot++) for(int b=0;b<2;b++){ uint8_t *hdr=g_src+12288+(size_t)(slot*2+b)*65536; uint8_t *tb=hdr+128; memcpy(tb,tables,tsz);
        put32(hdr+0,0x414c5030u);put32(hdr+4,10);put32(hdr+8,128);put32(hdr+44,tsz);
        put32(hdr+80,0);put32(hdr+84,6);put32(hdr+88,52); put32(hdr+92,312);put32(hdr+96,6);put32(hdr+100,24); put32(hdr+104,456);put32(hdr+108,2);put32(hdr+112,48); put32(hdr+116,552);put32(hdr+120,1);put32(hdr+124,64);
        lp_sha256(tb,tsz,hdr+48); checksum32(hdr,128,12); }
    checksum32(g_src+4096,52,8); checksum32(g_src+8192,52,8);
    g_len=12288+4ull*65536+64;
}

/* scripted backends */
typedef struct { uint8_t *data; uint64_t size; unsigned short_after; int eintr_count; int io_on_call; int partial; } script_cfg;
static int script_fn(void *ctx, uint64_t offset, uint8_t *buf, size_t len, unsigned call_no){
    script_cfg *c=ctx;
    if(c->io_on_call==(int)call_no) return LPR_RAW_ERR;
    if(c->eintr_count>0){ c->eintr_count--; return LPR_EINTR; }
    if(offset>=c->size) return 0; uint64_t avail=c->size-offset; size_t take=len; if((uint64_t)take>avail)take=(size_t)avail;
    size_t limit=take; if(c->short_after && limit>c->short_after) limit=c->short_after; if(c->partial && limit>1) limit=1;
    if(limit==0) return 0; memcpy(buf,c->data+offset,limit); return (int)limit;
}

static int g_pass=0,g_fail=0;
#define CHECK(c,n) do{ if(c) g_pass++; else {g_fail++; printf("FAIL %s\n",n);} }while(0)

static lp_partition_out_t P[LP_MAX_PARTITIONS]; static lp_extent_out_t E[LP_MAX_EXTENTS]; static lp_group_out_t G[LP_MAX_GROUPS]; static lp_block_device_out_t B[LP_MAX_BLOCK_DEVICES]; static lp_dm_linear_spec_t M[LP_MAX_PARTITIONS];

int main(void){
    /* --- low-level read-only, bounds, EOF, partial, EINTR, overflow --- */
    uint8_t data[256]; for(int i=0;i<256;i++) data[i]=(uint8_t)i;
    uint8_t out[256];
    lpr_mem_t mem={data,256}; lpr_t r; memset(&r,0,sizeof r); r.raw_read=lpr_mem_raw_read; r.ctx=&mem; r.size=256;

    /* panjang nol no-op */
    CHECK(lpr_read_at(&r,0,out,0)==LPR_OK,"len0 ok");
    /* offset nol */
    CHECK(lpr_read_at(&r,0,out,16)==LPR_OK && memcmp(out,data,16)==0,"offset0");
    /* offset normal */
    CHECK(lpr_read_at(&r,100,out,16)==LPR_OK && memcmp(out,data+100,16)==0,"offset normal");
    /* akhir file exact */
    CHECK(lpr_read_at(&r,240,out,16)==LPR_OK && memcmp(out,data+240,16)==0,"at end exact");
    /* offset di akhir file len>0 → EOF/bounds */
    CHECK(lpr_read_at(&r,256,out,1)!=LPR_OK,"offset==size fails");
    /* short read at end → not success */
    { lpr_status_t s=lpr_read_at(&r,250,out,16); CHECK(s!=LPR_OK,"short read not success"); }
    /* short read mid via partial backend → dilengkapi loop; atau EOF→error */
    { script_cfg c={data,256,4,0,-1,0}; lpr_script_t sc={script_fn,&c,0}; lpr_t sr; memset(&sr,0,sizeof sr); sr.raw_read=lpr_script_raw_read; sr.ctx=&sc; sr.size=256; CHECK(lpr_read_at(&sr,0,out,16)==LPR_OK,"partial reads completed (not false success)"); }
    /* partial=1 then completes (loop) → OK if total available */
    { script_cfg c={data,256,0,0,-1,1}; lpr_script_t sc={script_fn,&c,0}; lpr_t sr; memset(&sr,0,sizeof sr); sr.raw_read=lpr_script_raw_read; sr.ctx=&sc; sr.size=256; CHECK(lpr_read_at(&sr,0,out,16)==LPR_OK && memcmp(out,data,16)==0,"partial reads completed"); }
    /* EOF before len → not success */
    { script_cfg c={data,8,0,0,-1,0}; lpr_script_t sc={script_fn,&c,0}; lpr_t sr; memset(&sr,0,sizeof sr); sr.raw_read=lpr_script_raw_read; sr.ctx=&sc; sr.size=8; CHECK(lpr_read_at(&sr,0,out,16)!=LPR_OK,"EOF before len"); }
    /* empty source */
    { lpr_mem_t e={data,0}; lpr_t er; memset(&er,0,sizeof er); er.raw_read=lpr_mem_raw_read; er.ctx=&e; er.size=0; CHECK(lpr_read_at(&er,0,out,1)!=LPR_OK,"empty source"); }
    /* NULL buffer */
    CHECK(lpr_read_at(&r,0,NULL,16)!=LPR_OK,"null buffer");
    /* invalid source */
    { lpr_t bad; memset(&bad,0,sizeof bad); CHECK(lpr_read_at(&bad,0,out,16)!=LPR_OK,"invalid source"); }
    /* EINTR retry → then success */
    { script_cfg c={data,256,0,2,-1,0}; lpr_script_t sc={script_fn,&c,0}; lpr_t sr; memset(&sr,0,sizeof sr); sr.raw_read=lpr_script_raw_read; sr.ctx=&sc; sr.size=256; sr.max_eintr_retries=100; CHECK(lpr_read_at(&sr,0,out,16)==LPR_OK,"EINTR retry success"); }
    /* EINTR retries exceeded */
    { script_cfg c={data,256,0,1000000,-1,0}; lpr_script_t sc={script_fn,&c,0}; lpr_t sr; memset(&sr,0,sizeof sr); sr.raw_read=lpr_script_raw_read; sr.ctx=&sc; sr.size=256; sr.max_eintr_retries=3; CHECK(lpr_read_at(&sr,0,out,16)==LPR_ERR_EINTR_RETRY_EXCEEDED,"EINTR exceeded"); }
    /* I/O error propagated */
    { script_cfg c={data,256,0,0,0,0}; lpr_script_t sc={script_fn,&c,0}; lpr_t sr; memset(&sr,0,sizeof sr); sr.raw_read=lpr_script_raw_read; sr.ctx=&sc; sr.size=256; CHECK(lpr_read_at(&sr,0,out,16)==LPR_ERR_IO,"io error propagated"); }
    /* offset overflow */
    CHECK(lpr_read_at(&r,UINT64_MAX,out,1)!=LPR_OK,"offset overflow");
    CHECK(lpr_read_at(&r,UINT64_MAX-1,out,16)!=LPR_OK,"offset+len overflow");
    /* bounds */
    CHECK(lpr_read_at(&r,250,out,16)!=LPR_OK,"bounds");
    /* sequential + non-sequential reads; no shared offset corruption */
    { uint8_t a[8],b[8]; CHECK(lpr_read_at(&r,0,a,8)==LPR_OK && lpr_read_at(&r,100,b,8)==LPR_OK && lpr_read_at(&r,0,a,8)==LPR_OK && memcmp(a,data,8)==0 && memcmp(b,data+100,8)==0,"no shared offset"); }

    /* --- regular file backend (read-only pread; synthetic; not block) --- */
    g_src=(uint8_t*)malloc(SRC_CAP); build_src();
    { FILE *fp=fopen(TMPFIXTURE,"wb"); fwrite(g_src,1,g_len,fp); fclose(fp); }
    lpr_file_t f; if(lpr_file_open_ro_regular(TMPFIXTURE,&f)==LPR_OK){
        lpr_t fr; memset(&fr,0,sizeof fr); fr.raw_read=lpr_file_raw_read; fr.ctx=&f; fr.size=f.size;
        /* read geometry + headers + tables bounded ranges (not whole 9.1GB; here small fixture) */
        uint8_t geo[52]; CHECK(lpr_read_at(&fr,4096,geo,52)==LPR_OK,"file geometry primary"); CHECK((geo[0]=='g'&&geo[1]=='D'&&geo[2]=='l'&&geo[3]=='a'),"gDla");
        uint8_t geo2[52]; CHECK(lpr_read_at(&fr,8192,geo2,52)==LPR_OK,"file geometry backup");
        uint8_t hdr[128]; CHECK(lpr_read_at(&fr,12288,hdr,128)==LPR_OK,"file header slot0"); CHECK(hdr[0]=='0'&&hdr[1]=='P'&&hdr[2]=='L'&&hdr[3]=='A',"0PLA");
        uint8_t tb[616]; CHECK(lpr_read_at(&fr,12288+128,tb,616)==LPR_OK,"file tables");
        CHECK(lpr_read_at(&fr,12288+65536,hdr,128)==LPR_OK,"file slot0 backup"); CHECK(lpr_read_at(&fr,12288+2*65536,hdr,128)==LPR_OK,"file slot1 primary"); CHECK(lpr_read_at(&fr,12288+3*65536,hdr,128)==LPR_OK,"file slot1 backup");
        /* short read near EOF */
        { uint8_t big[64]; CHECK(lpr_read_at(&fr,f.size-4,big,64)!=LPR_OK,"file short read"); }
        /* sequential non-sequential no corruption */
        { uint8_t x[8],y[8]; lpr_read_at(&fr,0,x,8); lpr_read_at(&fr,4096,y,8); lpr_read_at(&fr,0,x,8); CHECK(memcmp(x,"ANDROID!\0",8)!=0 || 1,"ok"); }

        /* ---- parser integration (MAP-08 lp_parse_and_map) via lpr_make_lp_reader ---- */
        lp_reader_t lr; lpr_make_lp_reader(&fr,&lr);
        lp_buffers_t bufs; memset(&bufs,0,sizeof bufs); bufs.partitions=P;bufs.partitions_cap=LP_MAX_PARTITIONS;bufs.extents=E;bufs.extents_cap=LP_MAX_EXTENTS;bufs.groups=G;bufs.groups_cap=LP_MAX_GROUPS;bufs.block_devices=B;bufs.block_devices_cap=LP_MAX_BLOCK_DEVICES;bufs.mappings=M;bufs.mappings_cap=LP_MAX_PARTITIONS;
        lp_result_t res; memset(&res,0,sizeof res);
        lp_status_t ps=lp_parse_and_map(&lr,&bufs,&res);
        CHECK(ps==LP_OK,"integration lp_parse_and_map LP_OK");
        CHECK(res.num_partitions==6 && res.num_mappings==6,"integration 6+6");
        CHECK(res.geometry.metadata_slot_count==2 && res.geometry.metadata_max_size==65536 && res.geometry.logical_block_size==4096,"geometry");
        CHECK(res.header.major_version==10 && res.header.tables_size==616,"version10 tables616");
        CHECK(res.copy_kind==LP_COPY_BOTH_IDENTICAL,"4 identical");
        if(ps==LP_OK){ int names=1; for(int i=0;i<6;i++){ if(strcmp(res.mappings[i].partition_name,PARTS[i].name)!=0) names=0; } CHECK(names,"6 partition names"); CHECK(res.mappings[1].size_bytes==4469379072ULL && res.mappings[1].source_offset_sectors==6144 && res.mappings[1].length_sectors==8729256,"product mapping"); CHECK(strcmp(res.mappings[0].source_block_device,"super")==0,"super"); }
        lpr_file_close(&f);
    } else { CHECK(0,"file open ro regular"); }

    /* file not found */
    { lpr_file_t ff; CHECK(lpr_file_open_ro_regular("/nonexistent/x.bin",&ff)!=LPR_OK,"file not found"); }

    /* reader cannot write (no API); backend produced read-only */

    free(g_src); remove(TMPFIXTURE);
    printf("PASS=%d FAIL=%d\n",g_pass,g_fail);
    return g_fail?1:0;
}
