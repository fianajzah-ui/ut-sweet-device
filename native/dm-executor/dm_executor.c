#include "dm_executor.h"
#include <string.h>
#include <stdint.h>

/* ---------- validation ---------- */
static int u64_add_ok(uint64_t a, uint64_t b, uint64_t *r){ if(UINT64_MAX-a<b) return 0; *r=a+b; return 1; }

/* validasi himpunan mapping-set; fail-closed; tidak menghitung ulang parser. */
static dmx_status_t validate_set(const dmx_mapping_t *maps, size_t n){
    if(!maps) return DMX_ERR_INPUT;
    if(n==0) return DMX_ERR_EMPTY;
    for(size_t i=0;i<n;i++){
        const dmx_mapping_t *m=&maps[i];
        if(!m->validated) return DMX_ERR_NOT_VALIDATED;
        if(!dmx_name_ok(m->partition_name,DMX_NAME_MAX)) return DMX_ERR_NAME;
        if(!dmx_name_ok(m->source_block_device,DMX_NAME_MAX)) return DMX_ERR_SOURCE;
        if(m->target_type!=0) return DMX_ERR_TARGET;            /* hanya LINEAR */
        if(m->length_sectors==0) return DMX_ERR_RANGE;          /* no empty */
        uint64_t end;
        if(!u64_add_ok(m->source_offset_sectors,m->length_sectors,&end)) return DMX_ERR_OVERFLOW;
        if(!u64_add_ok(m->logical_start_sector,m->length_sectors,&end)) return DMX_ERR_OVERFLOW;
        /* duplicate logical names */
        for(size_t j=i+1;j<n;j++){ if(strcmp(m->partition_name,maps[j].partition_name)==0) return DMX_ERR_DUP; }
    }
    /* overlap pada source (same source_block_device; physical ranges) — kondisi tidak valid */
    for(size_t i=0;i<n;i++){
        if(maps[i].target_type!=0) continue;
        uint64_t ai_end; if(!u64_add_ok(maps[i].source_offset_sectors,maps[i].length_sectors,&ai_end)) return DMX_ERR_OVERFLOW;
        for(size_t j=i+1;j<n;j++){
            if(maps[j].target_type!=0) continue;
            if(strcmp(maps[i].source_block_device,maps[j].source_block_device)!=0) continue;
            uint64_t aj_end; if(!u64_add_ok(maps[j].source_offset_sectors,maps[j].length_sectors,&aj_end)) return DMX_ERR_OVERFLOW;
            if(maps[i].source_offset_sectors < aj_end && maps[j].source_offset_sectors < ai_end) return DMX_ERR_OVERLAP;
        }
    }
    return DMX_OK;
}

/* ---------- mock backend invocation ---------- */
static dmx_status_t emit(dmx_mock_t *mock, dmx_op_t op, const char *name, uint64_t id, size_t idx, const char *table, int sim_error){
    dmx_mock_event_t ev; memset(&ev,0,sizeof ev); ev.op=op; ev.mock_id=id; ev.mapping_index=idx; ev.called=1; ev.simulate_error=sim_error;
    if(name){ size_t n=strlen(name); if(n>=DMX_NAME_MAX) n=DMX_NAME_MAX-1; memcpy(ev.name,name,n); ev.name[n]=0; }
    if(table){ size_t n=strlen(table); if(n>=sizeof ev.table) n=sizeof ev.table-1; memcpy(ev.table,table,n); ev.table[n]=0; }
    if(mock->log && mock->log_len < mock->log_cap) mock->log[mock->log_len++]=ev;
    if(!mock->backend) return DMX_ERR_BACKEND;
    int rc=mock->backend(mock->ctx,&ev);
    return rc==0 ? DMX_OK : DMX_ERR_BACKEND;
}

/* ---------- execute MOCK ---------- */
dmx_status_t dmx_execute(dmx_mock_t *mock, const dmx_mapping_t *maps, size_t num_maps, int pipeline_status, dmx_result_t *out){
    if(!out) return DMX_ERR_INPUT; memset(out,0,sizeof *out); out->mappings_total=num_maps; out->cleanup_status=DMX_OK;
    if(!mock) return DMX_ERR_INPUT;
    if(pipeline_status!=DMX_PIPE_SUCCESS){ out->status=DMX_ERR_STATE; return out->status; }   /* only pipeline-validated mapping */
    dmx_status_t v=validate_set(maps,num_maps); if(v!=DMX_OK){ out->status=v; return v; }      /* no partial */

    /* table serialize per mapping (no DM); collect rendered */
    /* execute: per mapping create+load+resume+status, then cleanup; but conceptually whole device one mapping per partition... */
    /* Simplest: per logical partition a separate mock DM device. order preserved. */
    uint64_t *created = NULL; /* no dynamic alloc; track created ids in a bounded local array */
    uint64_t created_ids[256]; size_t ncreated=0;
    dmx_status_t rc=DMX_OK; dmx_status_t first_err=DMX_OK;

    for(size_t i=0;i<num_maps && rc==DMX_OK;i++){
        const dmx_mapping_t *m=&maps[i];
        uint64_t id = mock->next_mock_id++;
        /* 1 CREATE */
        dmx_status_t s=emit(mock,DMX_OP_CREATE,m->partition_name,id,i,NULL,0);
        if(s!=DMX_OK){ rc=s; if(!first_err)first_err=s; break; }
        out->any_created=1; if(ncreated<256) created_ids[ncreated++]=id; out->mappings_done++;
        /* render dm-linear text */
        char table[512]; size_t tlen=0;
        if(dmx_render_linear(m,table,sizeof table,&tlen)!=0){ rc=DMX_ERR_SERIALIZE; if(!first_err)first_err=rc; break; }
        /* 2 TABLE_LOAD */
        s=emit(mock,DMX_OP_TABLE_LOAD,m->partition_name,id,i,table,0); if(s!=DMX_OK){ rc=s; if(!first_err)first_err=s; break; }
        /* 3 RESUME */
        s=emit(mock,DMX_OP_RESUME,m->partition_name,id,i,NULL,0); if(s!=DMX_OK){ rc=s; if(!first_err)first_err=s; break; }
        /* 4 STATUS_VERIFY */
        s=emit(mock,DMX_OP_STATUS_VERIFY,m->partition_name,id,i,NULL,0); if(s!=DMX_OK){ rc=DMX_ERR_STATUS_VERIFY; if(!first_err)first_err=rc; break; }
    }
    (void)created;

    /* cleanup: hanya ids yang berhasil dibuat; suspend+remove; no double remove; jangan milik executor lain. */
    dmx_status_t cleanup_rc=DMX_OK;
    for(size_t k=ncreated; k-- > 0; ){
        uint64_t id=created_ids[k];
        dmx_status_t s1=emit(mock,DMX_OP_SUSPEND,NULL,id,k,NULL,0);
        dmx_status_t s2=emit(mock,DMX_OP_REMOVE,NULL,id,k,NULL,0);
        if(s2==DMX_OK) out->mappings_removed++;
        if(cleanup_rc==DMX_OK && (s1!=DMX_OK||s2!=DMX_OK)) cleanup_rc=DMX_ERR_CLEANUP;
    }
    /* hitung active tersisa = created - removed (mock semantics) */
    out->active_left = (int)(ncreated - out->mappings_removed);
    out->cleanup_status=cleanup_rc;

    if(rc!=DMX_OK){ out->status=first_err; }
    else if(cleanup_rc!=DMX_OK){ out->status=DMX_ERR_CLEANUP; }
    else { out->status=DMX_OK; }
    return out->status;
}

const char *dmx_op_str(dmx_op_t op){
    switch(op){ case DMX_OP_CREATE:return "DM_DEV_CREATE"; case DMX_OP_TABLE_LOAD:return "DM_TABLE_LOAD"; case DMX_OP_RESUME:return "DM_DEV_SUSPEND(resume,flag clear)"; case DMX_OP_STATUS_VERIFY:return "DM_DEV_STATUS"; case DMX_OP_SUSPEND:return "DM_DEV_SUSPEND(suspend,DM_SUSPEND_FLAG)"; case DMX_OP_REMOVE:return "DM_DEV_REMOVE"; default:return "UNKNOWN"; }
}
const char *dmx_status_str(dmx_status_t st){
    switch(st){ case DMX_OK:return "DMX_OK"; case DMX_ERR_INPUT:return "DMX_ERR_INPUT"; case DMX_ERR_EMPTY:return "DMX_ERR_EMPTY"; case DMX_ERR_COUNT:return "DMX_ERR_COUNT"; case DMX_ERR_NAME:return "DMX_ERR_NAME"; case DMX_ERR_SOURCE:return "DMX_ERR_SOURCE"; case DMX_ERR_TARGET:return "DMX_ERR_TARGET"; case DMX_ERR_RANGE:return "DMX_ERR_RANGE"; case DMX_ERR_OVERFLOW:return "DMX_ERR_OVERFLOW"; case DMX_ERR_DUP:return "DMX_ERR_DUP"; case DMX_ERR_OVERLAP:return "DMX_ERR_OVERLAP"; case DMX_ERR_NOT_VALIDATED:return "DMX_ERR_NOT_VALIDATED"; case DMX_ERR_SERIALIZE:return "DMX_ERR_SERIALIZE"; case DMX_ERR_BUFFER:return "DMX_ERR_BUFFER"; case DMX_ERR_BACKEND:return "DMX_ERR_BACKEND"; case DMX_ERR_STATUS_VERIFY:return "DMX_ERR_STATUS_VERIFY"; case DMX_ERR_CLEANUP:return "DMX_ERR_CLEANUP"; case DMX_ERR_STATE:return "DMX_ERR_STATE"; default:return "DMX_ERR_UNKNOWN"; }
}
