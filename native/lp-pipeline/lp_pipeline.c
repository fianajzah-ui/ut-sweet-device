#include "lp_pipeline.h"
#include <string.h>

static nlp_status_t map_discovery(bd_status_t s){
    switch(s){
        case BD_OK: return NLP_SUCCESS;
        case BD_NOT_FOUND: return NLP_DISCOVERY_NOT_FOUND;
        case BD_AMBIGUOUS: return NLP_DISCOVERY_AMBIGUOUS;
        case BD_INCOMPLETE: return NLP_DISCOVERY_INVALID;
        case BD_INVALID: return NLP_DISCOVERY_INVALID;
        case BD_MISMATCH: return NLP_DISCOVERY_INVALID;
        case BD_PERMISSION: return NLP_DISCOVERY_PERMISSION;
        case BD_IO_ERROR: return NLP_DISCOVERY_IO_ERROR;
        default: return NLP_DISCOVERY_IO_ERROR;
    }
}

nlp_status_t nlp_run(const nlp_config_t *cfg, nlp_output_t *out){
    if(!out) return NLP_INVALID_INPUT;
    memset(out,0,sizeof *out); out->status=NLP_INVALID_INPUT; out->discovery_status=BD_IO_ERROR; out->lp_error=LP_OK; out->reader_status=LPR_OK; out->mapping_count=0;
    if(!cfg) return NLP_INVALID_INPUT;
    if(!cfg->sysfs_block_dir||!cfg->want_partname||!cfg->reader_factory) return NLP_INVALID_INPUT;
    if(!cfg->disc_store||cfg->disc_cap==0) return NLP_INVALID_INPUT;
    /* lp buffers sanity (caller-owned) */
    const lp_buffers_t *lb=&cfg->lp_buffers;
    if(!lb->partitions||!lb->extents||!lb->groups||!lb->block_devices||!lb->mappings) return NLP_INVALID_INPUT;
    if(lb->partitions_cap==0||lb->extents_cap==0||lb->groups_cap==0||lb->block_devices_cap==0||lb->mappings_cap==0) return NLP_INVALID_INPUT;

    /* ---- Tahap A: discovery MAP-11 (read-only sysfs; no block read; no silent pick) ---- */
    bd_scan_result_t scan; memset(&scan,0,sizeof scan); scan.candidates=cfg->disc_store; scan.cap=cfg->disc_cap;
    bd_status_t bs = bd_scan_super(&cfg->fs, cfg->sysfs_block_dir, cfg->devnode_root?cfg->devnode_root:"/dev", cfg->want_partname, &scan);
    out->discovery_status=bs;
    nlp_status_t mapped=map_discovery(bs);
    if(bs!=BD_OK){
        /* pertahankan status yang tepat; pisahkan NOT FOUND vs kandidat super tapi invalid/mismatch */
        if(bs==BD_NOT_FOUND){
            for(size_t i=0;i<scan.num_candidates;i++){ const bd_candidate_t *c=&scan.candidates[i];
                if(c->identity_super && c->status==BD_MISMATCH){ out->status=NLP_DISCOVERY_INVALID; return out->status; }
                if(c->identity_super && (c->status==BD_INVALID||c->status==BD_INCOMPLETE)){ out->status=NLP_DISCOVERY_INVALID; return out->status; }
            }
        }
        out->status=mapped; return out->status;
    }

    /* kandidat tervalidasi persis satu (MAP-11 sudah fail-closed; verify again) */
    const bd_candidate_t *chosen=NULL;
    for(size_t i=0;i<scan.num_candidates;i++){ const bd_candidate_t *c=&scan.candidates[i]; if(c->identity_super && c->status==BD_OK){ if(chosen){ out->status=NLP_DISCOVERY_AMBIGUOUS; return out->status; } chosen=c; } }
    if(!chosen){ out->status=NLP_DISCOVERY_NOT_FOUND; return out->status; }
    if(!chosen->devnode_matches || !chosen->devnode_is_block || !chosen->devnode_found){ out->status=NLP_DISCOVERY_INVALID; return out->status; }
    out->candidate=*chosen; out->candidate_valid=1;

    /* ---- Tahap B: read-only reader MAP-12 ---- */
    lpr_t reader; memset(&reader,0,sizeof reader);
    int created=0; nlp_status_t ret=NLP_SUCCESS;
    if(cfg->reader_factory(cfg->reader_factory_ctx, chosen, &reader)!=0){ out->status=NLP_READER_ERROR; out->reader_status=LPR_ERR_SOURCE; return out->status; }
    created=1;
    if(!reader.raw_read){ out->status=NLP_READER_ERROR; out->reader_status=LPR_ERR_SOURCE; goto cleanup; }

    /* ---- Tahap C: parser MAP-08 (not re-implemented; no DM) ---- */
    {
        lp_reader_t lpr; lpr_make_lp_reader(&reader,&lpr);
        memset(&out->lp_result,0,sizeof out->lp_result);
        /* pass caller-owned output buffers through parser */
        out->lp_result.partitions=lb->partitions; out->lp_result.extents=lb->extents; out->lp_result.groups=lb->groups; out->lp_result.block_devices=lb->block_devices; out->lp_result.mappings=lb->mappings;
        lp_status_t ps=lp_parse_and_map(&lpr, lb, &out->lp_result);
        out->lp_error=ps;
        if(ps!=LP_OK){ out->status=NLP_PARSER_ERROR; out->mapping_count=0; out->lp_result.num_mappings=0; ret=NLP_PARSER_ERROR; goto cleanup; }
        /* Tahap D: output — parser-validated mapping; tidak reinterpretasi; no partial */
        out->mapping_count=out->lp_result.num_mappings;
        if(out->mapping_count==0){ out->status=NLP_OUTPUT_INCOMPLETE; ret=NLP_OUTPUT_INCOMPLETE; goto cleanup; }
        out->status=NLP_SUCCESS; ret=NLP_SUCCESS;
    }

cleanup:
    if(created && cfg->reader_destroy){ cfg->reader_destroy(cfg->reader_factory_ctx,&reader); }
    return ret==NLP_SUCCESS?out->status:ret;
}

const char *nlp_status_str(nlp_status_t st){
    switch(st){
        case NLP_SUCCESS: return "SUCCESS";
        case NLP_INVALID_INPUT: return "INVALID_INPUT";
        case NLP_DISCOVERY_NOT_FOUND: return "DISCOVERY_NOT_FOUND";
        case NLP_DISCOVERY_AMBIGUOUS: return "DISCOVERY_AMBIGUOUS";
        case NLP_DISCOVERY_INVALID: return "DISCOVERY_INVALID";
        case NLP_DISCOVERY_PERMISSION: return "DISCOVERY_PERMISSION";
        case NLP_DISCOVERY_IO_ERROR: return "DISCOVERY_IO_ERROR";
        case NLP_READER_ERROR: return "READER_ERROR";
        case NLP_PARSER_ERROR: return "PARSER_ERROR";
        case NLP_OUTPUT_INCOMPLETE: return "OUTPUT_INCOMPLETE";
        default: return "UNKNOWN";
    }
}
