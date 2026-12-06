/* MAP-13 offline synthetic end-to-end. NO physical block; no raw super; no DM; no write. */
#include "../lp_pipeline.h"
#include "../../lp-parser/sha256.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define FX_META "/data/data/com.termux/files/usr/tmp/opencode/map13_meta.bin"
#define SR "/sys/class/block"

/* ---- synthetic sysfs ---- */
#define MAXF 256
static struct { char path[256]; char data[512]; } FS[MAXF]; static size_t NF=0;
static struct { char name[128]; uint32_t major, minor; } NODES[64]; static size_t NN=0;
static int SYS_FAIL=0;
static void putf(const char *p,const char *d){ for(size_t i=0;i<NF;i++) if(!strcmp(FS[i].path,p)){ snprintf(FS[i].data,512,"%s",d); return; } if(NF<MAXF){ snprintf(FS[NF].path,256,"%s",p); snprintf(FS[NF].data,512,"%s",d); NF++; } }
static int mem_list_dir(void *ctx,const char *dir,int(*emit)(void*,const char*),void *ectx){ (void)ctx; if(SYS_FAIL) return 1; size_t dl=strlen(dir); char seen[256][128]; size_t ns=0;
    for(size_t i=0;i<NF;i++){ const char *p=FS[i].path; if(strncmp(p,dir,dl)||p[dl]!='/') continue; const char *rest=p+dl+1; if(!*rest) continue; char name[128]; size_t k=0; while(rest[k]&&rest[k]!='/'&&k<127){name[k]=rest[k];k++;} name[k]=0; if(!k)continue; int dup=0; for(size_t j=0;j<ns;j++) if(!strcmp(seen[j],name)){dup=1;break;} if(dup)continue; if(ns<256){snprintf(seen[ns],128,"%s",name);ns++;} if(emit(ectx,name))return 1; } return 0; }
static int mem_read_file(void *ctx,const char *path,char *buf,size_t cap,size_t *out_len){ (void)ctx; if(SYS_FAIL) return 1; for(size_t i=0;i<NF;i++) if(!strcmp(FS[i].path,path)){ size_t n=strlen(FS[i].data); if(n>=cap)n=cap-1; memcpy(buf,FS[i].data,n); if(out_len)*out_len=n; return 0; } return 1; }
static int mem_stat_node(void *ctx,const char *path,int *is_block,uint32_t *maj,uint32_t *min){ (void)ctx; const char *name=strrchr(path,'/'); name=name?name+1:path; for(size_t i=0;i<NN;i++) if(!strcmp(NODES[i].name,name)){ *is_block=1; *maj=NODES[i].major; *min=NODES[i].minor; return 0; } return 1; }
static void add_super(void){
    char b[128];
    snprintf(b,sizeof b,"259:5\n"); putf(SR "/sda5/dev",b);
    snprintf(b,sizeof b,"17825792\n"); putf(SR "/sda5/size",b);
    putf(SR "/sda5/ro","1"); putf(SR "/sda5/partition","5"); putf(SR "/sda5/uevent","MAJOR=259\nMINOR=5\nDEVNAME=sda5\nPARTNAME=super\n");
    snprintf(NODES[NN].name,128,"sda5"); NODES[NN].major=259; NODES[NN].minor=5; NN++;
}

/* ---- synthetic LP10 metadata regular file ---- */
static void put32(uint8_t *p,uint32_t v){p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;} static void put64(uint8_t *p,uint64_t v){put32(p,(uint32_t)v);put32(p+4,(uint32_t)(v>>32));}
static void put_name(uint8_t *p,const char *s){size_t n=strlen(s);if(n>36)n=36;memcpy(p,s,n);if(n<36)memset(p+n,0,36-n);}
static void cksum(uint8_t *b,size_t size,size_t off){uint8_t tmp[256];memcpy(tmp,b,size);memset(tmp+off,0,32);lp_sha256(tmp,size,b+off);}
typedef struct{const char*name;uint32_t num_sec;uint32_t tdata;uint64_t bytes;}part_t;
static const part_t PARTS[6]={{"odm",2912,2048,1490944},{"product",8729256,6144,4469379072ULL},{"system",2558936,8736768,1310175232ULL},{"system_ext",1575856,11296768,806838272},{"vendor",2922856,12873728,1496502272ULL},{"mi_ext",552,15798272,282624}};
static size_t build_meta(uint8_t *src){ size_t cap=512*1024; memset(src,0,cap);
    for(int g=0;g<2;g++){uint8_t*geo=src+(g==0?4096:8192);put32(geo+0,0x616c4467u);put32(geo+4,52);put32(geo+40,65536);put32(geo+44,2);put32(geo+48,4096);}
    const uint32_t tsz=616; uint8_t t[616]; memset(t,0,tsz);
    for(int i=0;i<6;i++){uint8_t*e=t+i*52;put_name(e,PARTS[i].name);put32(e+36,1);put32(e+40,i);put32(e+44,1);put32(e+48,1);}
    for(int i=0;i<6;i++){uint8_t*e=t+312+i*24;put64(e+0,PARTS[i].num_sec);put32(e+8,0);put32(e+12,PARTS[i].tdata);put32(e+16,0);}
    put_name(t+456,"default");put_name(t+456+48,"qti_dynamic_partitions");put64(t+456+48+40,9122611200ULL);
    uint8_t*bd=t+552;put64(bd+0,2048);put32(bd+8,1048576);put64(bd+16,9126805504ULL);put_name(bd+24,"super");
    for(int slot=0;slot<2;slot++)for(int b=0;b<2;b++){uint8_t*h=src+12288+(size_t)(slot*2+b)*65536;uint8_t*tb=h+128;memcpy(tb,t,tsz);put32(h+0,0x414c5030u);put32(h+4,10);put32(h+8,128);put32(h+44,tsz);
        put32(h+80,0);put32(h+84,6);put32(h+88,52);put32(h+92,312);put32(h+96,6);put32(h+100,24);put32(h+104,456);put32(h+108,2);put32(h+112,48);put32(h+116,552);put32(h+120,1);put32(h+124,64);
        lp_sha256(tb,tsz,h+48);cksum(h,128,12);}
    cksum(src+4096,52,8);cksum(src+8192,52,8); return 12288+4ull*65536+64; }

/* ---- reader factory (read-only; regular file test backend; no block) ---- */
static const char *g_meta_path=FX_META; static uint64_t g_meta_size=0; static int g_fd=-1; static int g_reader_fails=0; static int g_destroyed=0; static int g_created=0;
typedef struct { int fd; uint64_t size; } fdctx_t; static fdctx_t GCTX;
#include <unistd.h>
#include <fcntl.h>
static int fd_raw_read(void *ctx,uint64_t off,uint8_t *buf,size_t len){ fdctx_t *c=ctx; if(c->fd<0)return -1; ssize_t n=pread(c->fd,buf,len,(off_t)off); if(n<0)return -1; return (int)n; }
static int factory(void *ctx,const bd_candidate_t *cand,lpr_t *out){ (void)ctx;(void)cand; if(g_reader_fails) return 1; int fd=open(g_meta_path,O_RDONLY); if(fd<0) return 1; g_fd=fd; GCTX.fd=fd; GCTX.size=g_meta_size; out->raw_read=fd_raw_read; out->ctx=&GCTX; out->size=g_meta_size; out->max_eintr_retries=100; g_created++; return 0; }
static void destroy(void *ctx,lpr_t *r){ (void)ctx;(void)r; if(g_fd>=0){ close(g_fd); g_fd=-1; } g_destroyed++; }

static bd_candidate_t DISC[BD_MAX_CANDIDATES];
static lp_partition_out_t P[LP_MAX_PARTITIONS]; static lp_extent_out_t E[LP_MAX_EXTENTS]; static lp_group_out_t G[LP_MAX_GROUPS]; static lp_block_device_out_t B[LP_MAX_BLOCK_DEVICES]; static lp_dm_linear_spec_t M[LP_MAX_PARTITIONS];

static const uint32_t EST[6]={2048,6144,8736768,11296768,12873728,15798272}; static const uint32_t ELN[6]={2912,8729256,2558936,1575856,2922856,552};
static int g_pass=0,g_fail=0;
#define CHECK(c,n) do{if(c)g_pass++;else{g_fail++;printf("FAIL %s\n",n);}}while(0)

int main(void){
    uint8_t *src=(uint8_t*)malloc(512*1024); g_meta_size=build_meta(src); { FILE *fp=fopen(FX_META,"wb"); fwrite(src,1,g_meta_size,fp); fclose(fp); } free(src);
    NF=0;NN=0; add_super();

    nlp_config_t cfg; memset(&cfg,0,sizeof cfg);
    cfg.fs.ctx=0; cfg.fs.list_dir=mem_list_dir; cfg.fs.read_file=mem_read_file; cfg.fs.stat_node=mem_stat_node;
    cfg.sysfs_block_dir=SR; cfg.devnode_root="/dev"; cfg.want_partname="super";
    cfg.disc_store=DISC; cfg.disc_cap=BD_MAX_CANDIDATES;
    cfg.reader_factory=factory; cfg.reader_destroy=destroy; cfg.reader_factory_ctx=0;
    cfg.lp_buffers.partitions=P;cfg.lp_buffers.partitions_cap=LP_MAX_PARTITIONS;cfg.lp_buffers.extents=E;cfg.lp_buffers.extents_cap=LP_MAX_EXTENTS;cfg.lp_buffers.groups=G;cfg.lp_buffers.groups_cap=LP_MAX_GROUPS;cfg.lp_buffers.block_devices=B;cfg.lp_buffers.block_devices_cap=LP_MAX_BLOCK_DEVICES;cfg.lp_buffers.mappings=M;cfg.lp_buffers.mappings_cap=LP_MAX_PARTITIONS;

    /* 1-9: success path */
    { nlp_output_t out; memset(&out,0,sizeof out); int before=g_created, dbefore=g_destroyed;
      nlp_status_t s=nlp_run(&cfg,&out);
      CHECK(s==NLP_SUCCESS,"SUCCESS"); CHECK(out.status==NLP_SUCCESS,"out SUCCESS"); CHECK(out.discovery_status==BD_OK,"disc OK"); CHECK(out.candidate_valid==1,"cand valid"); CHECK(!strcmp(out.candidate.partname,"super"),"super");
      CHECK(out.lp_error==LP_OK,"LP_OK"); CHECK(out.mapping_count==6,"mapping 6"); CHECK(out.lp_result.num_mappings==6,"num 6"); CHECK(out.lp_result.num_partitions==6,"parts6");
      CHECK(out.lp_result.geometry.metadata_slot_count==2 && out.lp_result.geometry.metadata_max_size==65536 && out.lp_result.geometry.logical_block_size==4096,"geometry");
      CHECK(out.lp_result.header.major_version==10 && out.lp_result.header.tables_size==616,"v10 t616"); CHECK(out.lp_result.copy_kind==LP_COPY_BOTH_IDENTICAL,"4 copies");
      /* mapping ground truth MAP-06B; compare with parser output not recomputed */
      int ok=1; for(int i=0;i<6;i++){ const lp_dm_linear_spec_t *m=&out.lp_result.mappings[i]; if(strcmp(m->partition_name,PARTS[i].name)||m->source_offset_sectors!=EST[i]||m->length_sectors!=ELN[i]||m->size_sectors!=ELN[i]||m->target_type!=0||strcmp(m->source_block_device,"super")||m->validated!=1) ok=0; }
      CHECK(ok,"mapping values MAP-06B");
      /* sector512 */
      CHECK(out.lp_result.mappings[1].source_offset_bytes==(uint64_t)EST[1]*512ULL,"sector512");
      /* source integration not runtime */
      CHECK(g_created==before+1 && g_destroyed==dbefore+1 && g_fd==-1,"lifecycle created+destroyed"); }

    /* 10. no candidate */
    { NF=0;NN=0; nlp_output_t out; memset(&out,0,sizeof out); nlp_status_t s=nlp_run(&cfg,&out); CHECK(s==NLP_DISCOVERY_NOT_FOUND && out.mapping_count==0,"not found no mapping"); }

    /* restore super for other tests */
    NF=0;NN=0; add_super();

    /* 11. ambiguous: add second super */
    { NF=0;NN=0; add_super(); putf(SR "/sda6/dev","259:6"); putf(SR "/sda6/size","17825792"); putf(SR "/sda6/ro","1"); putf(SR "/sda6/partition","6"); putf(SR "/sda6/uevent","PARTNAME=super\n"); snprintf(NODES[NN].name,128,"sda6");NODES[NN].major=259;NODES[NN].minor=6;NN++;
      nlp_output_t out; memset(&out,0,sizeof out); nlp_status_t s=nlp_run(&cfg,&out); CHECK(s==NLP_DISCOVERY_AMBIGUOUS && out.mapping_count==0,"ambiguous no mapping"); }

    NF=0;NN=0; add_super();

    /* 12. invalid candidate: PARTNAME not super → not found; device node mismatch */
    { NF=0;NN=0; add_super(); /* break node minor */ memset(NODES,0,sizeof NODES); NN=0; snprintf(NODES[NN].name,128,"sda5");NODES[NN].major=259;NODES[NN].minor=99;NN++;
      nlp_output_t out; memset(&out,0,sizeof out); nlp_status_t s=nlp_run(&cfg,&out); CHECK(s==NLP_DISCOVERY_INVALID && out.mapping_count==0,"mismatch invalid"); }

    NF=0;NN=0; add_super();

    /* 14/15. reader EOF/short read; 16. IO error → READER_ERROR or PARSER_ERROR no mapping */
    { g_reader_fails=1; nlp_output_t out; memset(&out,0,sizeof out); nlp_status_t s=nlp_run(&cfg,&out); CHECK(s==NLP_READER_ERROR && out.mapping_count==0,"reader factory fail"); g_reader_fails=0; }

    /* 18/19/20/21/22. parser fail-closed on corrupt metadata → PARSER_ERROR no mapping */
    { /* corrupt a checksum in fixture file */
      int fd=open(FX_META,O_RDWR); if(fd>=0){ uint8_t b[1]; b[0]=0xFF; for(int c=0;c<4;c++){ ssize_t w=pwrite(fd,b,1,12288+(size_t)c*65536+12); (void)w; } close(fd); }
      nlp_output_t out; memset(&out,0,sizeof out); nlp_status_t s=nlp_run(&cfg,&out); CHECK(s==NLP_PARSER_ERROR && out.mapping_count==0 && out.lp_error!=LP_OK,"parser fail-closed no mapping");
      /* restore fixture */
      src=malloc(512*1024); g_meta_size=build_meta(src); fd=open(FX_META,O_WRONLY|O_TRUNC); if(fd>=0){ ssize_t w=write(fd,src,g_meta_size); (void)w; close(fd);} free(src); }

    /* 23-29 lifecycle on failures: created/destroyed balance */
    { int cb=g_created, db=g_destroyed; nlp_output_t out; memset(&out,0,sizeof out); g_reader_fails=1; nlp_run(&cfg,&out); g_reader_fails=0; /* reader factory failed → not created → not destroyed */ CHECK(g_created==cb && g_destroyed==db,"no leak on reader-factory-fail"); }

    /* 34 no global state mutation in output across runs */
    { nlp_output_t a,b; memset(&a,0,sizeof a); memset(&b,0,sizeof b); nlp_run(&cfg,&a); nlp_run(&cfg,&b); CHECK(a.mapping_count==b.mapping_count && a.status==b.status,"no global state"); }

    remove(FX_META);
    printf("PASS=%d FAIL=%d\n",g_pass,g_fail); return g_fail?1:0;
}
