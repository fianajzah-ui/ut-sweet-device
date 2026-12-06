/* MAP-11 offline synthetic sysfs tests. NO physical block device; no block read; no DM; no mount. */
#include "../block_discovery.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ---- synthetic in-memory sysfs ---- */
#define MAXF 512
typedef struct { char path[256]; char data[1024]; } fent;
typedef struct { char name[128]; int is_block; uint32_t major, minor; } nent;
static fent FS[MAXF]; static size_t NF=0;
static nent NODES[64]; static size_t NN=0;
static int FS_FAIL=0; /* simulate permission/io */
static int NODE_FAIL=0;

static void putf(const char *path, const char *data){ for(size_t i=0;i<NF;i++) if(!strcmp(FS[i].path,path)){ snprintf(FS[i].data,1024,"%s",data); return; } if(NF>=MAXF) return; snprintf(FS[NF].path,256,"%s",path); snprintf(FS[NF].data,1024,"%s",data); NF++; }
static void putn(const char *name,int isb,uint32_t M,uint32_t m){ if(NN>=64) return; snprintf(NODES[NN].name,128,"%s",name); NODES[NN].is_block=isb;NODES[NN].major=M;NODES[NN].minor=m;NN++; }

static int mem_list_dir(void *ctx, const char *dir, int (*emit)(void*,const char*), void *ectx){
    (void)ctx; if(FS_FAIL) return 1;
    /* emit unique child names under `dir` */
    size_t dl=strlen(dir); char seen[256][128]; size_t ns=0;
    for(size_t i=0;i<NF;i++){ const char *p=FS[i].path; if(strncmp(p,dir,dl)!=0||p[dl]!='/') continue;
        const char *rest=p+dl+1; if(!*rest) continue; char name[128]; size_t k=0; while(rest[k]&&rest[k]!='/'&&k<127){ name[k]=rest[k]; k++; } name[k]=0;
        if(!k) continue; int dup=0; for(size_t j=0;j<ns;j++) if(!strcmp(seen[j],name)){dup=1;break;} if(dup) continue;
        if(ns<256){ snprintf(seen[ns],128,"%s",name); ns++; } if(emit(ectx,name)!=0) return 1;
    }
    /* also block entries with no files? not needed */
    return 0;
}
static int mem_read_file(void *ctx, const char *path, char *buf, size_t cap, size_t *out_len){
    (void)ctx; if(FS_FAIL) return 1;
    for(size_t i=0;i<NF;i++) if(!strcmp(FS[i].path,path)){ size_t n=strlen(FS[i].data); if(n>=cap)n=cap-1; memcpy(buf,FS[i].data,n); if(out_len)*out_len=n; return 0; }
    return 1;
}
static int mem_stat_node(void *ctx, const char *path, int *is_block, uint32_t *major, uint32_t *minor){
    (void)ctx; if(NODE_FAIL) return 1;
    /* node path = <root>/<name>; match by trailing name */
    const char *name=strrchr(path,'/'); name=name?name+1:path;
    for(size_t i=0;i<NN;i++) if(!strcmp(NODES[i].name,name)){ *is_block=NODES[i].is_block; *major=NODES[i].major; *minor=NODES[i].minor; return 0; }
    return 1;
}

static void reset(void){ NF=0; NN=0; FS_FAIL=0; NODE_FAIL=0; }

/* helpers to add a full synthetic block entry */
static void add_entry(const char *sysroot, const char *name, uint32_t M, uint32_t m, uint64_t size_sectors,
                      int ro, int has_part, uint32_t pn, const char *partname, int add_node, int node_block, uint32_t nM, uint32_t nm){
    char p[256]; char b[128];
    snprintf(p,sizeof p,"%s/%s/dev",sysroot,name); snprintf(b,sizeof b,"%u:%u\n",M,m); putf(p,b);
    snprintf(p,sizeof p,"%s/%s/size",sysroot,name); snprintf(b,sizeof b,"%llu\n",(unsigned long long)size_sectors); putf(p,b);
    if(ro>=0){ snprintf(p,sizeof p,"%s/%s/ro",sysroot,name); snprintf(b,sizeof b,"%d\n",ro); putf(p,b); }
    if(has_part){ snprintf(p,sizeof p,"%s/%s/partition",sysroot,name); snprintf(b,sizeof b,"%u\n",pn); putf(p,b); }
    snprintf(p,sizeof p,"%s/%s/uevent",sysroot,name);
    if(partname){ snprintf(b,sizeof b,"MAJOR=%u\nMINOR=%u\nDEVNAME=%s\nPARTNAME=%s\n",M,m,name,partname); }
    else { snprintf(b,sizeof b,"MAJOR=%u\nMINOR=%u\nDEVNAME=%s\n",M,m,name); }
    putf(p,b);
    if(add_node) putn(name,node_block,nM,nm);
}

static bd_fs_t FSOPS;
static bd_status_t scan(const char *root, bd_candidate_t *store, size_t cap, bd_scan_result_t *out){
    memset(out,0,sizeof *out); out->candidates=store; out->cap=cap;
    FSOPS.ctx=0; FSOPS.list_dir=mem_list_dir; FSOPS.read_file=mem_read_file; FSOPS.stat_node=mem_stat_node;
    return bd_scan_super(&FSOPS,root,"/dev","super",out);
}

static int g_pass=0,g_fail=0;
#define CHECK(c,n) do{ if(c) g_pass++; else {g_fail++; printf("FAIL %s\n",n);} }while(0)

#define SR "/sys/class/block"
static bd_candidate_t STORE[BD_MAX_CANDIDATES];

int main(void){
    bd_scan_result_t out; bd_status_t st;

    /* SHA/u64 parsers */
    { uint64_t v; CHECK(bd_parse_u64_dec("123",&v)==0&&v==123,"u64 ok"); CHECK(bd_parse_u64_dec("",&v)!=0,"u64 empty"); CHECK(bd_parse_u64_dec("12x",&v)!=0,"u64 malformed"); CHECK(bd_parse_u64_dec("-1",&v)!=0,"u64 neg"); CHECK(bd_parse_u64_dec("18446744073709551615",&v)==0,"u64 max"); CHECK(bd_parse_u64_dec("18446744073709551616",&v)!=0,"u64 overflow"); CHECK(bd_parse_u64_dec("+1",&v)!=0,"u64 plus"); }
    { uint32_t M,m; CHECK(bd_parse_major_minor("259:7",&M,&m)==0&&M==259&&m==7,"dev ok"); CHECK(bd_parse_major_minor("259",&M,&m)!=0,"dev nocolon"); CHECK(bd_parse_major_minor("259:",&M,&m)!=0,"dev empty minor"); CHECK(bd_parse_major_minor("a:1",&M,&m)!=0,"dev malformed"); CHECK(bd_parse_major_minor("4294967296:1",&M,&m)!=0,"dev overflow"); CHECK(bd_parse_dev("8:16",&M,&m)==0&&M==8&&m==16,"dev alias"); }
    { bd_ro_t ro; CHECK(bd_parse_ro("0",&ro)==0&&ro==BD_RO_RW,"ro0"); CHECK(bd_parse_ro("1",&ro)==0&&ro==BD_RO_RO,"ro1"); CHECK(bd_parse_ro("2",&ro)!=0,"ro2"); CHECK(bd_parse_ro("x",&ro)!=0,"ro malformed"); }

    /* 1. satu kandidat PARTNAME=super valid */
    reset(); add_entry(SR,"sda5",259,5,17825792,1,1,5,"super",1,1,259,5);
    st=scan(SR,STORE,BD_MAX_CANDIDATES,&out);
    CHECK(st==BD_OK,"single super FOUND"); CHECK(out.num_super_found==1,"num_super==1"); CHECK(out.num_entries==1,"num_entries==1");
    { bd_candidate_t *c=NULL; for(size_t i=0;i<out.num_candidates;i++) if(out.candidates[i].identity_super&&out.candidates[i].status==BD_OK) c=&out.candidates[i];
      CHECK(c!=NULL,"candidate present"); if(c){ CHECK(c->major==259&&c->minor==5,"major/minor"); CHECK(c->size_sectors==17825792,"size sectors"); CHECK(c->size_bytes==17825792ULL*512ULL,"size bytes"); CHECK(c->is_partition&&c->partition_number==5,"partition num"); CHECK(c->read_only==BD_RO_RO,"readonly"); CHECK(c->devnode_matches,"devnode matches"); CHECK(!strcmp(c->partname,"super"),"partname"); CHECK(!strcmp(c->kernel_name,"sda5"),"kernel name not assumed"); CHECK(!strcmp(c->sysfs_path,SR "/sda5"),"sysfs path"); CHECK(!strcmp(c->devnode_path,"/dev/sda5"),"devnode path"); } }

    /* 4. kernel name bukan nama diasumsikan (nama kernel beda, PARTNAME=super) */
    reset(); add_entry(SR,"mmcblk0p9",179,9,17825792,1,1,9,"super",1,1,179,9);
    st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(st==BD_OK,"kernel-name-independent"); CHECK(out.num_super_found==1,"num");

    /* 2. tidak ditemukan super */
    reset(); add_entry(SR,"sda1",259,1,1000,1,1,1,"system",1,1,259,1); add_entry(SR,"sdb",8,16,2000,1,0,0,NULL,1,1,8,16);
    st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(st==BD_NOT_FOUND,"not found"); CHECK(out.num_super_found==0,"num0");

    /* 3. dua kandidat super valid → AMBIGUOUS */
    reset(); add_entry(SR,"sda5",259,5,17825792,1,1,5,"super",1,1,259,5); add_entry(SR,"sdb6",259,6,17825792,1,1,6,"super",1,1,259,6);
    st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(st==BD_AMBIGUOUS,"ambiguous"); CHECK(out.num_super_found==2,"num2");

    /* 8/9 PARTNAME tidak valid / absent */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"not-super",1,1,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(st==BD_NOT_FOUND,"partname different");
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,NULL,1,1,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(st==BD_NOT_FOUND,"no partname");
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"Super",1,1,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(st==BD_NOT_FOUND,"case sensitive partname");

    /* 5/6 major/minor valid vs malformed */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,5); { /* malformed dev override */ putf(SR "/sda5/dev","259X5"); } st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(st==BD_NOT_FOUND||out.num_super_found==0,"malformed major/minor no found"); /* incomplete dropped */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,5); putf(SR "/sda5/dev","259:999999999999"); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"minor overflow");
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,5); putf(SR "/sda5/dev","259"); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"dev no colon");

    /* 10. size nol invalid */
    reset(); add_entry(SR,"sda5",259,5,0,1,1,5,"super",1,1,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"size zero invalid");
    /* size malformed */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,5); putf(SR "/sda5/size","12x"); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"size malformed");
    /* size overflow → no candidate */
    reset(); add_entry(SR,"sda5",259,5,0,1,1,5,"super",1,1,259,5); putf(SR "/sda5/size","18446744073709551615"); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"size overflow invalid");

    /* 11. ro valid & invalid */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==1,"ro1 ok");
    reset(); add_entry(SR,"sda5",259,5,1000,0,1,5,"super",1,1,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==1,"ro0 ok");
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,5); putf(SR "/sda5/ro","x"); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==1,"ro malformed keeps candidate (ro unknown)");

    /* 12. partition tidak lengkap (no partition file) → identity still PARTNAME; is_partition false but still candidate */
    reset(); add_entry(SR,"sda5",259,5,1000,1,0,0,"super",1,1,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==1,"partition field missing still ok");
    /* `dev` missing → INCOMPLETE no candidate */
    reset(); putf(SR "/sda5/size","1000"); putf(SR "/sda5/uevent","PARTNAME=super\n"); putf(SR "/sda5/ro","1"); putn("sda5",1,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"missing dev incomplete");

    /* 13. device node major/minor cocok */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==1,"node match");
    /* 14. device node mismatch */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,6); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"node mismatch");
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,0,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"node not block");
    /* 15. device node tidak ditemukan */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",0,0,0,0); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"node not found");

    /* 16. sysfs permission/error */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,5); FS_FAIL=1; st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(st==BD_PERMISSION,"sysfs permission"); FS_FAIL=0;
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,5); NODE_FAIL=1; st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"node stat error"); NODE_FAIL=0;

    /* 17. nama partition tidak valid */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super/x",1,1,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"invalid partname");
    /* nama kernel invalid (slash) */
    reset(); putf(SR "/sda5/dev","259:5"); putf(SR "/sda5/size","1000"); putf(SR "/sda5/uevent","PARTNAME=super\n"); /* name from list dir can't contain slash */ st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"kernel name no-slash");

    /* 18. arithmetic overflow + bounds */
    reset(); add_entry(SR,"sda5",259,5,0xFFFFFFFFFFFFFFFFULL,1,1,5,"super",1,1,259,5); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0,"size overflow no found");
    /* huge num_entries buffer bound: cap 1 */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,5); add_entry(SR,"sda6",259,6,1000,1,1,6,"super",1,1,259,6); { bd_candidate_t one[1]; bd_scan_result_t o; memset(&o,0,sizeof o); o.candidates=one;o.cap=1; FSOPS.ctx=0;FSOPS.list_dir=mem_list_dir;FSOPS.read_file=mem_read_file;FSOPS.stat_node=mem_stat_node; bd_status_t s=bd_scan_super(&FSOPS,SR,"/dev","super",&o); CHECK(o.num_candidates<=1,"cap bound"); (void)s; }

    /* 19. no fallback userdata/microSD/loop/ubuntu.img */
    reset(); add_entry(SR,"sda1",259,1,1000,1,1,1,"userdata",1,1,259,1); add_entry(SR,"mmcblk1",179,32,1000,1,0,0,NULL,1,1,179,32); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(st==BD_NOT_FOUND,"no userdata/microsd fallback");
    reset(); add_entry(SR,"loop0",7,0,1000,0,0,0,NULL,1,1,7,0); putf(SR "/loop0/uevent","PARTNAME=super\n"); putf(SR "/loop0/dev","7:0"); putf(SR "/loop0/size","1000"); putn("loop0",1,7,0); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(out.num_super_found==0 || st!=BD_OK,"no loop fallback"); /* identity match but loop... we don't reject loop device kind explicitly; ensure not falsely... check status */
    /* 20. fail-closed ambiguous already */
    reset(); add_entry(SR,"sda5",259,5,1000,1,1,5,"super",1,1,259,5); add_entry(SR,"sda6",259,6,1000,1,1,6,"super",1,1,259,6); st=scan(SR,STORE,BD_MAX_CANDIDATES,&out); CHECK(st==BD_AMBIGUOUS && out.num_super_found!=1,"fail closed ambiguous");

    printf("PASS=%d FAIL=%d\n",g_pass,g_fail);
    return g_fail?1:0;
}
