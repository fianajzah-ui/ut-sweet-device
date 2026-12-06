#include "block_discovery.h"
#include <string.h>
#include <stdio.h>
#include <stdint.h>

/* ---------- utils ---------- */
static int name_ok(const char *s, size_t maxlen){
    if(!s||!s[0]) return 0; size_t n=strlen(s); if(n>=maxlen) return 0;
    for(size_t i=0;i<n;i++){ unsigned char c=(unsigned char)s[i];
        if(c<0x20||c==0x7f||c=='/'||c=='\\'||c=='\0') return 0; }
    return 1;
}
static int str_eq(const char*a,const char*b){ return a&&b&&strcmp(a,b)==0; }

int bd_parse_u64_dec(const char *s, uint64_t *out){
    if(!s||!out) return 1; if(!s[0]) return 1;
    uint64_t v=0;
    /* trim leading spaces? sysfs usually plain; reject malformed */
    const char *p=s; while(*p==' '||*p=='\t'||*p=='\n'||*p=='\r') p++;
    if(!*p) return 1; if(*p=='+'||*p=='-') return 1; /* unsigned */
    for(; *p; p++){
        if(*p=='\n'||*p=='\r'||*p==' '||*p=='\t'){ /* trailing whitespace only */ const char *q=p; while(*q==' '||*q=='\t'||*q=='\n'||*q=='\r') q++; if(*q) return 1; break; }
        if(*p<'0'||*p>'9') return 1;
        unsigned d=(unsigned)(*p-'0');
        if (v > (UINT64_MAX - d)/10u) return 1; /* overflow */
        v=v*10u+d;
    }
    *out=v; return 0;
}

int bd_parse_major_minor(const char *s, uint32_t *major, uint32_t *minor){
    if(!s||!major||!minor) return 1;
    const char *colon=NULL; for(const char *p=s;*p;p++){ if(*p==':'){ colon=p; break; } }
    if(!colon||colon==s||!colon[1]) return 1;
    /* major/minor digits only, no sign, overflow→err, both < 2^32 */
    uint64_t M=0,m=0; const char *p=s;
    for(; p<colon; p++){ if(*p<'0'||*p>'9') return 1; unsigned d=*p-'0'; if(M>(UINT32_MAX-d)/10u) return 1; M=M*10u+d; }
    p=colon+1; for(; *p; p++){ if(*p=='\n'||*p=='\r') break; if(*p<'0'||*p>'9') return 1; unsigned d=*p-'0'; if(m>(UINT32_MAX-d)/10u) return 1; m=m*10u+d; }
    *major=(uint32_t)M; *minor=(uint32_t)m; return 0;
}
int bd_parse_dev(const char *s, uint32_t *major, uint32_t *minor){ return bd_parse_major_minor(s,major,minor); }

int bd_parse_ro(const char *s, bd_ro_t *out){
    if(!s||!out) return 1; uint64_t v; if(bd_parse_u64_dec(s,&v)) return 1; if(v>1) return 1; *out=(bd_ro_t)v; return 0;
}

/* KEY=VALUE lines; unknown keys ignored; no inference */
int bd_parse_uevent(const char *txt, bd_candidate_t *c){
    if(!txt||!c) return 1;
    /* we only set fields present; caller pre-clears */
    const char *p=txt;
    while(*p){
        const char *eol=p; while(*eol && *eol!='\n' && *eol!='\r') eol++;
        size_t len=(size_t)(eol-p);
        /* find '=' */
        const char *eq=NULL; for(const char *q=p;q<eol;q++){ if(*q=='='){ eq=q; break; } }
        if(eq){
            size_t klen=(size_t)(eq-p); size_t vlen=len-(klen+1); const char *val=eq+1;
            char key[64]; if(klen<sizeof key){ memcpy(key,p,klen); key[klen]=0;
                char valbuf[256]; size_t vc = vlen<sizeof valbuf-1? vlen : sizeof valbuf-1; memcpy(valbuf,val,vc); valbuf[vc]=0;
                /* trim trailing CR */
                if(vc && valbuf[vc-1]=='\r') valbuf[vc-1]=0;
                if(str_eq(key,"PARTNAME")){ if(name_ok(valbuf,BD_NAME_MAX)){ size_t n=strlen(valbuf); memcpy(c->partname,valbuf,n+1); c->has_partname=1; } }
                else if(str_eq(key,"DEVNAME")){ if(name_ok(valbuf,BD_NAME_MAX)){ size_t n=strlen(valbuf); memcpy(c->kernel_name,valbuf,n+1); } }
                /* MAJOR/MINOR diambil dari file `dev`; uevent PARTNAME/DEVNAME hanya identitas; tidak menyimpulkan. */
            }
        }
        p=eol; while(*p=='\n'||*p=='\r') p++;
    }
    return 0;
}

/* ---------- device node resolution (read-only; never create) ---------- */
void bd_resolve_devnode(const bd_fs_t *fs, const char *devnode_root, const char *kernel_name, bd_candidate_t *c){
    c->devnode_found=0; c->devnode_is_block=0; c->devnode_matches=0; c->devnode_path[0]=0;
    if(!fs||!fs->stat_node||!devnode_root||!kernel_name||!name_ok(kernel_name,BD_NAME_MAX)) return;
    /* kandidat path <root>/<kernel_name>; tidak dibuat; tidak di-block-read. by-name fallback TIDAK dipakai sebagai bukti. */
    size_t rl=strlen(devnode_root), kl=strlen(kernel_name); if(rl+kl+2>=BD_PATH_MAX) return;
    memcpy(c->devnode_path,devnode_root,rl); if(rl && devnode_root[rl-1]!='/') c->devnode_path[rl++]='/'; memcpy(c->devnode_path+rl,kernel_name,kl+1);
    int is_block=0; uint32_t M=0,m=0;
    if(fs->stat_node(fs->ctx,c->devnode_path,&is_block,&M,&m)!=0){ c->devnode_path[0]=0; return; }
    c->devnode_found=1; c->devnode_is_block=is_block; c->devnode_major=M; c->devnode_minor=m;
    c->devnode_matches = is_block && M==c->major && m==c->minor;
}

/* ---------- scan ---------- */
typedef struct { const bd_fs_t *fs; const char *dir; const char *want; const char *devroot; bd_scan_result_t *out; } scan_ctx_t;

static int add_candidate(bd_scan_result_t *out, const bd_candidate_t *c){
    if(out->num_candidates < out->cap){ out->candidates[out->num_candidates++]=*c; }
    return 0;
}

static int emit_name(void *vctx, const char *name){
    scan_ctx_t *sc=vctx;
    if(!name_ok(name,BD_NAME_MAX)) return 0;
    if(str_eq(name,".")||str_eq(name,"..")) return 0;
    sc->out->num_entries++;
    bd_candidate_t c; memset(&c,0,sizeof c); c.read_only=BD_RO_UNKNOWN; c.status=BD_INCOMPLETE;
    size_t nl=strlen(name); memcpy(c.kernel_name,name,nl+1);
    /* sysfs path */
    size_t dl=strlen(sc->dir); size_t need=dl+nl+2; if(need>=BD_PATH_MAX){ return 0; }
    memcpy(c.sysfs_path,sc->dir,dl); if(dl && sc->dir[dl-1]!='/') c.sysfs_path[dl++]='/'; memcpy(c.sysfs_path+dl,name,nl+1);

    char path[BD_PATH_MAX]; char buf[BD_UEVENT_MAX]; size_t outlen=0;

    /* `dev` major:minor (required) */
    snprintf(path,sizeof path,"%s/dev",c.sysfs_path);
    int dev_ok=0;
    if(sc->fs->read_file(sc->fs->ctx,path,buf,sizeof buf,&outlen)==0){ buf[outlen<sizeof buf?outlen:sizeof buf-1]=0; if(bd_parse_dev(buf,&c.major,&c.minor)==0) dev_ok=1; }
    /* `size` sectors512 (required) */
    snprintf(path,sizeof path,"%s/size",c.sysfs_path);
    int size_ok=0;
    if(sc->fs->read_file(sc->fs->ctx,path,buf,sizeof buf,&outlen)==0){ buf[outlen<sizeof buf?outlen:sizeof buf-1]=0; if(bd_parse_u64_dec(buf,&c.size_sectors)==0){ size_ok=1; if(c.size_sectors > UINT64_MAX/512u){ c.size_bytes=0; size_ok=0; } else c.size_bytes=c.size_sectors*512u; } }
    /* `ro` optional */
    snprintf(path,sizeof path,"%s/ro",c.sysfs_path);
    if(sc->fs->read_file(sc->fs->ctx,path,buf,sizeof buf,&outlen)==0){ buf[outlen<sizeof buf?outlen:sizeof buf-1]=0; bd_ro_t ro; if(bd_parse_ro(buf,&ro)==0) c.read_only=ro; }
    /* `partition` optional */
    snprintf(path,sizeof path,"%s/partition",c.sysfs_path);
    if(sc->fs->read_file(sc->fs->ctx,path,buf,sizeof buf,&outlen)==0){ buf[outlen<sizeof buf?outlen:sizeof buf-1]=0; uint64_t pn; if(bd_parse_u64_dec(buf,&pn)==0 && pn<=UINT32_MAX){ c.is_partition=1; c.partition_number=(uint32_t)pn; } }
    /* `uevent` PARTNAME */
    snprintf(path,sizeof path,"%s/uevent",c.sysfs_path);
    if(sc->fs->read_file(sc->fs->ctx,path,buf,sizeof buf,&outlen)==0){ size_t keep=outlen<sizeof buf-1?outlen:sizeof buf-1; buf[keep]=0; bd_parse_uevent(buf,&c); }
    /* identity: hanya PARTNAME==want (tidak nama-kernel; tidak ukuran) */
    int name_match = c.has_partname && sc->want && str_eq(c.partname,sc->want);
    c.identity_super = name_match;

    /* device node resolution (terpisah; tidak dibaca; tidak dibuat) */
    bd_resolve_devnode(sc->fs, sc->devroot?sc->devroot:"/dev", name, &c);

    /* klasifikasi fail-closed */
    int is_loop = (strncmp(name,"loop",4)==0); /* no loop device fallback; super bukan loop */
    if(is_loop){ c.status=BD_INVALID; c.identity_super=0; }
    else if(!dev_ok || !size_ok){ c.status=BD_INCOMPLETE; }
    else if(!name_match){ c.status=BD_NOT_FOUND; }       /* bukan kandidat; tetap dicatat */
    else if(c.size_sectors==0){ c.status=BD_INVALID; }   /* super size nol invalid */
    else if(!c.devnode_found){ c.status=BD_MISMATCH; }   /* device node tak dapat diverifikasi */
    else if(!c.devnode_matches){ c.status=BD_MISMATCH; }
    else { c.status=BD_OK; }

    add_candidate(sc->out,&c);
    return 0;
}

bd_status_t bd_scan_super(const bd_fs_t *fs, const char *sysfs_block_dir, const char *devnode_root, const char *want_partname, bd_scan_result_t *out){
    if(!out) return BD_IO_ERROR; out->num_entries=0; out->num_super_found=0; out->num_candidates=0; out->status=BD_NOT_FOUND;
    if(!fs||!fs->list_dir||!sysfs_block_dir||!want_partname||!name_ok(want_partname,BD_NAME_MAX)){ out->status=BD_INVALID; return out->status; }
    scan_ctx_t sc; sc.fs=fs; sc.dir=sysfs_block_dir; sc.want=want_partname; sc.devroot=devnode_root?devnode_root:"/dev"; sc.out=out;
    if(fs->list_dir(fs->ctx,sysfs_block_dir,emit_name,&sc)!=0){ out->status=BD_PERMISSION; return out->status; }
    /* hitung kandidat super valid */
    size_t valid=0, ambiguous_marker=0;
    for(size_t i=0;i<out->num_candidates;i++){ if(out->candidates[i].identity_super && out->candidates[i].status==BD_OK){ valid++; } }
    out->num_super_found=valid;
    if(valid==0){ out->status=BD_NOT_FOUND; }
    else if(valid==1){ out->status=BD_OK; }
    else { out->status=BD_AMBIGUOUS; }   /* >1 valid → fail closed; tidak pilih diam-diam */
    (void)ambiguous_marker;
    return out->status;
}

const char *bd_status_str(bd_status_t st){
    switch(st){
        case BD_OK: return "FOUND";
        case BD_NOT_FOUND: return "NOT FOUND";
        case BD_AMBIGUOUS: return "AMBIGUOUS";
        case BD_INCOMPLETE: return "INCOMPLETE";
        case BD_INVALID: return "INVALID";
        case BD_MISMATCH: return "MISMATCH";
        case BD_PERMISSION: return "PERMISSION";
        case BD_IO_ERROR: return "IO_ERROR";
        default: return "UNKNOWN";
    }
}
