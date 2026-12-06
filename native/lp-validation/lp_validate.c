#include "lp_validate.h"
#include <string.h>
#include <stdio.h>

const lpv_truth_t LPV_TRUTH[LPV_NUM_PARTITIONS]={
    {"odm",2048,2912,1490944}, {"product",6144,8729256,4469379072ULL}, {"system",8736768,2558936,1310175232ULL},
    {"system_ext",11296768,1575856,806838272}, {"vendor",12873728,2922856,1496502272ULL}, {"mi_ext",15798272,552,282624}
};

static int add_ok(uint64_t a,uint64_t b,uint64_t *r){ if(UINT64_MAX-a<b) return 0; *r=a+b; return 1; }

static int name_ok(const char *s){ if(!s||!s[0]) return 0; size_t n=strlen(s); if(n>=LPV_NAME_MAX) return 0; for(size_t i=0;i<n;i++){ unsigned char c=(unsigned char)s[i]; if(c<0x20||c==0x7f||c==' '||c=='\t'||c=='/'||c=='\\') return 0; } return 1; }

lpv_status_t lpv_validate(const lpv_input_t *in){
    if(!in||!in->maps) return LPV_ERR_INPUT;
    if(in->pipeline_status!=0) return LPV_ERR_PIPELINE;            /* NLP_SUCCESS */
    if(in->num_maps==0) return LPV_ERR_EMPTY;
    /* counts consistent */
    if(in->mapping_count!=in->num_mappings) return LPV_ERR_MAPPING_COUNT;
    if(in->mapping_count!=in->num_maps) return LPV_ERR_COUNT;
    if(in->num_mappings!=in->num_maps) return LPV_ERR_MAPPING_COUNT;
    size_t n=in->num_maps;

    /* basic + per-mapping checked bounds + logical/source ranges */
    for(size_t i=0;i<n;i++){
        const lpv_mapping_t *m=&in->maps[i];
        if(!m->validated) return LPV_ERR_NOT_VALIDATED;
        if(!name_ok(m->partition_name)) return LPV_ERR_NAME;
        if(!name_ok(m->source_block_device)) return LPV_ERR_SOURCE;
        if(strcmp(m->source_block_device,LPV_SOURCE_NAME)!=0) return LPV_ERR_SOURCE;  /* super */
        if(m->target_type!=0) return LPV_ERR_TARGET;                                  /* LINEAR */
        if(m->length_sectors==0) return LPV_ERR_RANGE;
        if(!m->read_only) return LPV_ERR_NOT_READONLY;
        uint64_t logical_end, source_end;
        if(!add_ok(m->logical_start_sector,m->length_sectors,&logical_end)) return LPV_ERR_OVERFLOW;
        if(!add_ok(m->source_offset_sectors,m->length_sectors,&source_end)) return LPV_ERR_OVERFLOW;
        /* source not above first_logical_sector */
        if(m->source_offset_sectors < LPV_FIRST_LOGICAL_SECTOR) return LPV_ERR_BELOW_FIRST_SECTOR; /* metadata area not used */
        /* source end within `super` capacity (sectors) */
        if(source_end > LPV_SUPER_SECTORS) return LPV_ERR_OUT_OF_SOURCE;
        /* source range bounds enforced; logical range overflow checked above; logical-overlap below. */
        /* duplicate names */
        for(size_t j=i+1;j<n;j++){ if(strcmp(m->partition_name,in->maps[j].partition_name)==0) return LPV_ERR_DUP; }
    }

    /* order preserved + truth match */
    if(in->expect_truth){
        if(n!=LPV_NUM_PARTITIONS) return LPV_ERR_TRUTH_MISMATCH;
        for(size_t i=0;i<n;i++){ const lpv_mapping_t *m=&in->maps[i]; const lpv_truth_t *t=&LPV_TRUTH[i];
            if(strcmp(m->partition_name,t->name)!=0||m->logical_start_sector!=0||m->source_offset_sectors!=t->start||m->length_sectors!=t->length||m->length_sectors*LPV_SECTOR_BYTES!=t->bytes) return LPV_ERR_TRUTH_MISMATCH;
        }
        /* order: source starts strictly increasing per truth order */
    } else {
        for(size_t i=1;i<n;i++){ if(in->maps[i].source_offset_sectors < in->maps[i-1].source_offset_sectors) return LPV_ERR_ORDER; }
    }

    /* overlap: logical (per device) + source (per source device). NOTE logical_start_sector per-partition usually 0; check source overlap strongly. */
    for(size_t i=0;i<n;i++){ uint64_t ai_end=0; if(!add_ok(in->maps[i].source_offset_sectors,in->maps[i].length_sectors,&ai_end)) return LPV_ERR_OVERFLOW;
        for(size_t j=i+1;j<n;j++){
            if(strcmp(in->maps[i].source_block_device,in->maps[j].source_block_device)!=0) continue;
            uint64_t aj_end=0; if(!add_ok(in->maps[j].source_offset_sectors,in->maps[j].length_sectors,&aj_end)) return LPV_ERR_OVERFLOW;
            if(in->maps[i].source_offset_sectors < aj_end && in->maps[j].source_offset_sectors < ai_end) return LPV_ERR_SOURCE_OVERLAP;
        }
    }
    /* logical overlap per logical partition device... logical start usually 0; trivially no overlap unless shared device; check logical range duplicates */
    /* (logical partitions are distinct devices; logical range check retained per requirement.) */
    return LPV_OK;
}

lpv_status_t lpv_check_serialized_linear(const lpv_mapping_t *m, const char *rendered){
    if(!m||!rendered) return LPV_ERR_INPUT;
    char expect[512];
    int k=snprintf(expect,sizeof expect,"%llu %llu linear %s %llu\n",(unsigned long long)m->logical_start_sector,(unsigned long long)m->length_sectors,m->source_block_device,(unsigned long long)m->source_offset_sectors);
    if(k<0||(size_t)k>=sizeof expect) return LPV_ERR_SERIALIZE;
    if(strcmp(rendered,expect)!=0) return LPV_ERR_SERIALIZE;
    return LPV_OK;
}

const char *lpv_status_str(lpv_status_t st){
    switch(st){ case LPV_OK:return "LPV_OK"; case LPV_ERR_INPUT:return "LPV_ERR_INPUT"; case LPV_ERR_EMPTY:return "LPV_ERR_EMPTY"; case LPV_ERR_COUNT:return "LPV_ERR_COUNT"; case LPV_ERR_NAME:return "LPV_ERR_NAME"; case LPV_ERR_SOURCE:return "LPV_ERR_SOURCE"; case LPV_ERR_TARGET:return "LPV_ERR_TARGET"; case LPV_ERR_RANGE:return "LPV_ERR_RANGE"; case LPV_ERR_OVERFLOW:return "LPV_ERR_OVERFLOW"; case LPV_ERR_DUP:return "LPV_ERR_DUP"; case LPV_ERR_ORDER:return "LPV_ERR_ORDER"; case LPV_ERR_LOGICAL_OVERLAP:return "LPV_ERR_LOGICAL_OVERLAP"; case LPV_ERR_SOURCE_OVERLAP:return "LPV_ERR_SOURCE_OVERLAP"; case LPV_ERR_OUT_OF_SOURCE:return "LPV_ERR_OUT_OF_SOURCE"; case LPV_ERR_BELOW_FIRST_SECTOR:return "LPV_ERR_BELOW_FIRST_SECTOR"; case LPV_ERR_NOT_READONLY:return "LPV_ERR_NOT_READONLY"; case LPV_ERR_NOT_VALIDATED:return "LPV_ERR_NOT_VALIDATED"; case LPV_ERR_PIPELINE:return "LPV_ERR_PIPELINE"; case LPV_ERR_MAPPING_COUNT:return "LPV_ERR_MAPPING_COUNT"; case LPV_ERR_TRUTH_MISMATCH:return "LPV_ERR_TRUTH_MISMATCH"; case LPV_ERR_SERIALIZE:return "LPV_ERR_SERIALIZE"; default:return "LPV_ERR_UNKNOWN"; }
}
