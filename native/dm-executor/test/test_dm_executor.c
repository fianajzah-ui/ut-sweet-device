/* MAP-14 mock-backend tests. NO real DM; no `/dev/mapper/control`; no ioctl; no dmsetup; no block; no mount; no write. */
#include "../dm_executor.h"
#include <stdio.h>
#include <string.h>

#define SRC "super"
static const uint32_t EST[6]={2048,6144,8736768,11296768,12873728,15798272}; static const uint32_t ELN[6]={2912,8729256,2558936,1575856,2922856,552};
static const char *NM[6]={"odm","product","system","system_ext","vendor","mi_ext"};

static dmx_mapping_t SIX[6];
static void build_six(void){ for(int i=0;i<6;i++){ memset(&SIX[i],0,sizeof SIX[i]); snprintf(SIX[i].partition_name,DMX_NAME_MAX,"%s",NM[i]); snprintf(SIX[i].source_block_device,DMX_NAME_MAX,SRC); SIX[i].logical_start_sector=0; SIX[i].length_sectors=ELN[i]; SIX[i].source_offset_sectors=EST[i]; SIX[i].target_type=0; SIX[i].validated=1; } }

/* mock backend */
typedef struct { int fail_op; int fail_at; int calls; } mockcfg;
static int mock_backend(void *ctx, dmx_mock_event_t *ev){ mockcfg *c=ctx; (void)ev; int idx=c->calls++; if(c->fail_op>=0 && ev->op==(dmx_op_t)c->fail_op && (c->fail_at<0 || idx==c->fail_at)) return 1; if(ev->simulate_error) return 1; return 0; }

static dmx_mock_event_t LOG[1024]; static mockcfg CFG;
static dmx_mock_t MK;

static int g_pass=0,g_fail=0;
#define CHECK(c,n) do{if(c)g_pass++;else{g_fail++;printf("FAIL %s\n",n);}}while(0)

int main(void){
    /* ---- serializer ---- */
    build_six(); char out[512]; size_t len=0;
    CHECK(dmx_render_linear(&SIX[1],out,sizeof out,&len)==0,"render ok");
    CHECK(strcmp(out,"0 8729256 linear super 6144\n")==0,"render format");
    CHECK(len==strlen(out),"len");
    CHECK(out[len]==0,"NUL");
    { dmx_mapping_t m=SIX[0]; m.validated=0; CHECK(dmx_render_linear(&m,out,sizeof out,&len)!=0,"not validated"); }
    { dmx_mapping_t m=SIX[0]; m.length_sectors=0; CHECK(dmx_render_linear(&m,out,sizeof out,&len)!=0,"zero len"); }
    { dmx_mapping_t m=SIX[0]; m.target_type=1; CHECK(dmx_render_linear(&m,out,sizeof out,&len)!=0,"non-linear"); }
    { dmx_mapping_t m=SIX[0]; snprintf(m.source_block_device,DMX_NAME_MAX,"super x"); CHECK(dmx_render_linear(&m,out,sizeof out,&len)!=0,"source token injection"); }
    { dmx_mapping_t m=SIX[0]; snprintf(m.source_block_device,DMX_NAME_MAX,"super/../x"); CHECK(dmx_render_linear(&m,out,sizeof out,&len)!=0,"source slash"); }
    { dmx_mapping_t m=SIX[0]; CHECK(dmx_render_linear(&m,out,4,&len)!=0,"small buffer no truncation success"); }
    { dmx_mapping_t m=SIX[0]; m.source_offset_sectors=UINT64_MAX-100; m.length_sectors=1000; CHECK(dmx_render_linear(&m,out,sizeof out,&len)!=0,"overflow"); }

    /* ---- executor MOCK ---- */
/* valid six */
    { build_six(); memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG;MK.log=LOG;MK.log_cap=1024;MK.next_mock_id=1; dmx_result_t R; memset(&R,0,sizeof R);
      dmx_status_t s=dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&R);
      CHECK(s==DMX_OK,"six success"); CHECK(R.status==DMX_OK,"status"); CHECK(R.mappings_total==6,"total6"); CHECK(R.mappings_done==6,"done6"); CHECK(R.mappings_removed==6,"removed6"); CHECK(R.active_left==0,"no active left"); CHECK(R.any_created==1,"created"); CHECK(R.cleanup_status==DMX_OK,"cleanup ok");
      /* order preserved; mock sequence per partition create→table→resume→status, then cleanup suspend+remove */
      CHECK(MK.log_len >= 6*4 + 12,"log len");
      int seq_ok=1; for(int i=0;i<6;i++){ if(MK.log[i*4+0].op!=DMX_OP_CREATE||MK.log[i*4+1].op!=DMX_OP_TABLE_LOAD||MK.log[i*4+2].op!=DMX_OP_RESUME||MK.log[i*4+3].op!=DMX_OP_STATUS_VERIFY) seq_ok=0; } CHECK(seq_ok,"op sequence");
      /* mapping preserved order; table content */
      CHECK(!strcmp(MK.log[1].table,"0 2912 linear super 2048\n"),"odm table"); CHECK(!strcmp(MK.log[4+1].table,"0 8729256 linear super 6144\n"),"product table"); CHECK(!strcmp(MK.log[4+1].name,"product"),"order");
      /* cleanup tail suspend+remove reverse */
      size_t base=6*4; CHECK(MK.log[base].op==DMX_OP_SUSPEND && MK.log[base+1].op==DMX_OP_REMOVE,"cleanup suspend+remove"); }

    /* single mapping */
    { dmx_mapping_t one=SIX[0]; memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG;MK.log=LOG;MK.log_cap=1024;MK.next_mock_id=1; dmx_result_t R; memset(&R,0,sizeof R); CHECK(dmx_execute(&MK,&one,1,DMX_PIPE_SUCCESS,&R)==DMX_OK,"single"); CHECK(R.mappings_done==1,"done1"); }

    /* mapping kosong */
    { memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG; dmx_result_t R; memset(&R,0,sizeof R); CHECK(dmx_execute(&MK,SIX,0,DMX_PIPE_SUCCESS,&R)==DMX_ERR_EMPTY,"empty"); CHECK(R.active_left==0 && !R.any_created,"empty no created"); }
    /* pipeline not success */
    { memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG; dmx_result_t R; memset(&R,0,sizeof R); CHECK(dmx_execute(&MK,SIX,6,1,&R)==DMX_ERR_STATE,"pipeline state"); CHECK(R.active_left==0,"no created on pipe fail"); }
    /* not validated */
    { build_six(); SIX[2].validated=0; memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG; dmx_result_t R; memset(&R,0,sizeof R); CHECK(dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&R)==DMX_ERR_NOT_VALIDATED,"not validated"); CHECK(R.active_left==0,"no partial"); }
    /* duplicate partition name */
    { build_six(); memcpy(SIX[3].partition_name,SIX[0].partition_name,DMX_NAME_MAX); memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG; dmx_result_t R; memset(&R,0,sizeof R); CHECK(dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&R)==DMX_ERR_DUP,"dup name"); }
    /* invalid partition name */
    { build_six(); snprintf(SIX[0].partition_name,DMX_NAME_MAX,"sys tem"); memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG; dmx_result_t R; memset(&R,0,sizeof R); CHECK(dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&R)==DMX_ERR_NAME,"invalid name"); }
    /* invalid source */
    { build_six(); snprintf(SIX[0].source_block_device,DMX_NAME_MAX,"super x"); memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG; dmx_result_t R; memset(&R,0,sizeof R); CHECK(dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&R)==DMX_ERR_SOURCE,"invalid source"); }
    /* invalid target type */
    { build_six(); SIX[1].target_type=1; memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG; dmx_result_t R; memset(&R,0,sizeof R); CHECK(dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&R)==DMX_ERR_TARGET,"invalid target"); }
    /* zero-length */
    { build_six(); SIX[0].length_sectors=0; memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG; dmx_result_t R; memset(&R,0,sizeof R); CHECK(dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&R)==DMX_ERR_RANGE,"zero length"); }
    /* overflow */
    { build_six(); SIX[0].source_offset_sectors=UINT64_MAX-10; SIX[0].length_sectors=100; memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG; dmx_result_t R; memset(&R,0,sizeof R); CHECK(dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&R)==DMX_ERR_OVERFLOW,"overflow"); }
    /* overlap source */
    { build_six(); SIX[1].source_offset_sectors=SIX[0].source_offset_sectors; /* product overlaps odm on same source */ memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG; dmx_result_t R; memset(&R,0,sizeof R); CHECK(dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&R)==DMX_ERR_OVERLAP,"overlap"); }

    /* backend failure at each stage + cleanup */
    for(int stage=DMX_OP_CREATE; stage<=DMX_OP_REMOVE; stage++){
        build_six(); memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=stage;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG;MK.log=LOG;MK.log_cap=1024;MK.next_mock_id=1; dmx_result_t R; memset(&R,0,sizeof R);
        dmx_status_t s=dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&R);
        CHECK(s!=DMX_OK,"stage failure not ok");
        if(stage!=DMX_OP_REMOVE){ CHECK(R.active_left==0,"cleanup no active left after stage failure"); }
        else { CHECK(R.cleanup_status==DMX_ERR_CLEANUP,"remove failure reported"); }
    }
    /* partial multi-partition failure at partition 3 create */
    { build_six(); memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=DMX_OP_CREATE;CFG.fail_at=8;MK.backend=mock_backend;MK.ctx=&CFG;MK.log=LOG;MK.log_cap=1024;MK.next_mock_id=1; dmx_result_t R; memset(&R,0,sizeof R); dmx_status_t s=dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&R); CHECK(s!=DMX_OK,"partial fail"); CHECK(R.active_left==0,"partial cleanup"); CHECK(R.mappings_removed==R.mappings_done,"remove created"); }

    /* cleanup remove failure → reported not hidden */
    { build_six(); memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=DMX_OP_REMOVE;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG;MK.log=LOG;MK.log_cap=1024;MK.next_mock_id=1; dmx_result_t R; memset(&R,0,sizeof R); dmx_status_t s=dmx_execute(&MK,SIX,1,DMX_PIPE_SUCCESS,&R); CHECK(s==DMX_ERR_CLEANUP,"remove failure reported"); CHECK(R.cleanup_status==DMX_ERR_CLEANUP,"cleanup status"); }

    /* no global state: two runs */
    { dmx_result_t a,b; memset(&a,0,sizeof a);memset(&b,0,sizeof b); memset(&MK,0,sizeof MK);memset(&CFG,0,sizeof CFG);CFG.fail_op=-1;CFG.fail_at=-1;MK.backend=mock_backend;MK.ctx=&CFG;MK.next_mock_id=1; build_six(); dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&a); dmx_execute(&MK,SIX,6,DMX_PIPE_SUCCESS,&b); CHECK(a.status==b.status && a.mappings_done==b.mappings_done,"no global state"); }

    printf("PASS=%d FAIL=%d\n",g_pass,g_fail); return g_fail?1:0;
}
