#include "dm_table.h"
#include <string.h>

int dmx_name_ok(const char *s, size_t maxlen){
    if(!s||!s[0]) return 0; size_t n=strlen(s); if(n>=maxlen) return 0;
    for(size_t i=0;i<n;i++){ unsigned char c=(unsigned char)s[i];
        if(c<0x20||c==0x7f) return 0;                 /* no control/newline */
        if(c==' '||c=='\t'||c=='/'||c=='\\') return 0; /* no whitespace/slash/token injection */
    }
    return 1;
}

static size_t u64toa(uint64_t v, char *buf){ char tmp[24]; size_t n=0; do{ tmp[n++]=(char)('0'+(v%10)); v/=10; }while(v); for(size_t i=0;i<n;i++) buf[i]=tmp[n-1-i]; return n; }

int dmx_render_linear(const dmx_mapping_t *m, char *out, size_t out_cap, size_t *out_len){
    if(!m||!out||!out_len||out_cap==0) return 1;
    if(!m->validated) return 2;
    if(m->target_type!=0 /* LINEAR */) return 3;
    if(m->length_sectors==0) return 4;                 /* no empty range */
    if(!dmx_name_ok(m->source_block_device,DMX_NAME_MAX)) return 5;
    /* overflow: source_offset + length must not wrap (and bound checks upstream; we don't invent bounds) */
    if(m->source_offset_sectors > UINT64_MAX - m->length_sectors) return 6;
    if(m->logical_start_sector > UINT64_MAX - m->length_sectors) return 7;
    size_t cap=out_cap; size_t pos=0; char num[24]; size_t nn; size_t slen=strlen(m->source_block_device);
    #define PUT(s,l) do{ if(pos+(l) >= cap) return 8; memcpy(out+pos,(s),(l)); pos+=(l); }while(0)  /* no truncation */
    nn=u64toa(m->logical_start_sector,num); PUT(num,nn); PUT(" ",1);
    nn=u64toa(m->length_sectors,num); PUT(num,nn); PUT(" ",1);
    PUT(DMX_TARGET_TYPE,sizeof(DMX_TARGET_TYPE)-1); PUT(" ",1);
    PUT(m->source_block_device,slen); PUT(" ",1);
    nn=u64toa(m->source_offset_sectors,num); PUT(num,nn); PUT("\n",1);
    out[pos]='\0'; *out_len=pos; return 0;
}
