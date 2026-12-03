#include "native_dp_render.h"
#include <string.h>

static int safe_name(const char *s, size_t max){ size_t n=strlen(s); if(n==0||n>=max) return 1; for(size_t i=0;i<n;i++){ unsigned char c=(unsigned char)s[i]; if(c<0x20||c==0x7f||c=='/'||c=='\\'||c==' ') return 1; } return 0; }

static size_t u64toa(uint64_t v, char *buf){ char tmp[24]; size_t n=0; do{ tmp[n++]=(char)('0'+(v%10)); v/=10; }while(v); for(size_t i=0;i<n;i++) buf[i]=tmp[n-1-i]; return n; }

int native_dp_render_dm_linear(const lp_dm_linear_spec_t *spec, char *out, size_t out_cap, size_t *out_len){
    if(!spec||!out||!out_len||out_cap==0) return 1;
    if(!spec->validated) return 2;
    if(spec->target_type!=LP_TARGET_TYPE_LINEAR) return 3;
    if(safe_name(spec->source_block_device,LP_NAME_MAX+1)) return 4;
    size_t cap=out_cap; size_t pos=0;
    char num[24]; size_t nn;
    #define PUT(s,len) do{ if(pos+(len)>=cap) return 5; memcpy(out+pos,(s),(len)); pos+=(len); }while(0)
    nn=u64toa(spec->logical_start_sector,num); PUT(num,nn);
    PUT(" ",1);
    nn=u64toa(spec->length_sectors,num); PUT(num,nn);
    PUT(" linear ",8);
    PUT(spec->source_block_device,strlen(spec->source_block_device));
    PUT(" ",1);
    nn=u64toa(spec->source_offset_sectors,num); PUT(num,nn);
    PUT("\n",1);
    out[pos]='\0'; *out_len=pos; return 0;
}
