#include "lp_reader.h"
#include <string.h>
#include <stdint.h>

/* POSIX for regular-file backend; guarded so host builds without unistd still compile the core. */
#if defined(__unix__) || defined(__APPLE__) || defined(__linux__) || defined(__ANDROID__)
#define LPR_HAVE_POSIX 1
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/stat.h>
#else
#define LPR_HAVE_POSIX 0
#endif

/* checked add */
static int add_ovf(uint64_t a, uint64_t b, uint64_t *r){ if(UINT64_MAX - a < b) return 1; *r=a+b; return 0; }

lpr_status_t lpr_read_at(const lpr_t *r, uint64_t offset, void *buf, size_t len){
    if(!r || !r->raw_read) return LPR_ERR_SOURCE;
    if(!buf) return LPR_ERR_BUFFER;
    if(len==0) return LPR_OK;                 /* panjang nol no-op; tidak baca */
    /* offset bound + overflow */
    uint64_t end;
    if(add_ovf(offset,(uint64_t)len,&end)) return LPR_ERR_OVERFLOW;
    if(r->size!=0 && end > r->size) return LPR_ERR_BOUNDS;
    /* offset overflow vs size */
    if(r->size!=0 && offset > r->size) return LPR_ERR_BOUNDS;

    uint8_t *dst=(uint8_t*)buf;
    size_t got=0; unsigned retries=0;
    uint32_t max_retry = r->max_eintr_retries ? r->max_eintr_retries : 100u;
    while(got < len){
        uint64_t cur_off;
        if(add_ovf(offset,(uint64_t)got,&cur_off)) return LPR_ERR_OVERFLOW;
        int n = r->raw_read(r->ctx, cur_off, dst+got, len-got);
        if(n==LPR_EINTR){
            if(retries++ >= max_retry) return LPR_ERR_EINTR_RETRY_EXCEEDED;
            continue;                          /* EINTR → retry; no partial-as-success */
        }
        if(n==LPR_RAW_ERR) return LPR_ERR_IO;
        if(n < 0) return LPR_ERR_IO;
        if((size_t)n > len - got) return LPR_ERR_IO;   /* backend bug; jangan overrun */
        if(n==0){
            /* EOF sebelum len terpenuhi */
            if(got==0) return LPR_ERR_EOF;
            return LPR_ERR_SHORT_READ;         /* partial read → error, bukan sukses */
        }
        got += (size_t)n;
    }
    return LPR_OK;
}

/* `lp_read_fn` signature `int (*)(void*,uint64_t,void*,size_t)`. */
int lpr_lp_read(void *ctx, uint64_t offset, void *buf, size_t len){
    return lpr_read_at((const lpr_t*)ctx, offset, buf, len)==LPR_OK ? 0 : 1;
}

void lpr_make_lp_reader(const lpr_t *r, lp_reader_t *out){
    if(!out) return; out->read=lpr_lp_read; out->ctx=(void*)r; out->size = r ? r->size : 0;
}

/* ---- memory backend ---- */
int lpr_mem_raw_read(void *ctx, uint64_t offset, uint8_t *buf, size_t len){
    const lpr_mem_t *m=(const lpr_mem_t*)ctx; if(!m||!m->data) return LPR_RAW_ERR;
    if(offset >= m->size) return 0;                       /* EOF */
    uint64_t avail = m->size - offset; size_t take = len; if((uint64_t)take > avail) take=(size_t)avail;
    if(take==0) return 0; memcpy(buf, m->data + offset, take); return (int)take;   /* partial bila kurang */
}

/* ---- regular-file backend (read-only pread; no shared offset; no write; not block) ---- */
int lpr_file_raw_read(void *ctx, uint64_t offset, uint8_t *buf, size_t len){
#if LPR_HAVE_POSIX
    const lpr_file_t *f=(const lpr_file_t*)ctx; if(!f||f->fd<0) return LPR_RAW_ERR;
    if(offset > (uint64_t)INT64_MAX) return LPR_RAW_ERR;
    for(;;){
        ssize_t n = pread(f->fd, buf, len, (off_t)offset);
        if(n<0){ if(errno==EINTR) return LPR_EINTR; return LPR_RAW_ERR; }
        return (int)n;                         /* 0=EOF; partial possible */
    }
#else
    (void)ctx;(void)offset;(void)buf;(void)len; return LPR_RAW_ERR;
#endif
}

lpr_status_t lpr_file_open_ro_regular(const char *path, lpr_file_t *out){
#if LPR_HAVE_POSIX
    if(!path||!out) return LPR_ERR_SOURCE;
    int fd = open(path, O_RDONLY);             /* read-only; no O_CREAT; no write; no block */
    if(fd<0) return (errno==EACCES||errno==EPERM) ? LPR_ERR_PERMISSION : LPR_ERR_IO;
    struct stat st; if(fstat(fd,&st)!=0){ close(fd); return LPR_ERR_IO; }
    if(!S_ISREG(st.st_mode)){ close(fd); return LPR_ERR_NOT_REGULAR; }  /* hanya regular file test backend */
    out->fd=fd; out->size=(uint64_t)st.st_size; return LPR_OK;
#else
    (void)path;(void)out; return LPR_ERR_SOURCE;
#endif
}

void lpr_file_close(lpr_file_t *f){
#if LPR_HAVE_POSIX
    if(f&&f->fd>=0){ close(f->fd); f->fd=-1; }
#else
    (void)f;
#endif
}

/* ---- scripted backend ---- */
int lpr_script_raw_read(void *ctx, uint64_t offset, uint8_t *buf, size_t len){
    lpr_script_t *s=(lpr_script_t*)ctx; if(!s||!s->fn) return LPR_RAW_ERR; unsigned cn=s->call_no++; return s->fn(s->inner,offset,buf,len,cn);
}

const char *lpr_status_str(lpr_status_t st){
    switch(st){
        case LPR_OK: return "LPR_OK";
        case LPR_ERR_NULL: return "LPR_ERR_NULL";
        case LPR_ERR_SOURCE: return "LPR_ERR_SOURCE";
        case LPR_ERR_IO: return "LPR_ERR_IO";
        case LPR_ERR_PERMISSION: return "LPR_ERR_PERMISSION";
        case LPR_ERR_EINTR_RETRY_EXCEEDED: return "LPR_ERR_EINTR_RETRY_EXCEEDED";
        case LPR_ERR_SHORT_READ: return "LPR_ERR_SHORT_READ";
        case LPR_ERR_EOF: return "LPR_ERR_EOF";
        case LPR_ERR_BOUNDS: return "LPR_ERR_BOUNDS";
        case LPR_ERR_OFFSET: return "LPR_ERR_OFFSET";
        case LPR_ERR_OVERFLOW: return "LPR_ERR_OVERFLOW";
        case LPR_ERR_LEN_ZERO: return "LPR_ERR_LEN_ZERO";
        case LPR_ERR_BUFFER: return "LPR_ERR_BUFFER";
        case LPR_ERR_NOT_REGULAR: return "LPR_ERR_NOT_REGULAR";
        case LPR_ERR_WRITE_DENIED: return "LPR_ERR_WRITE_DENIED";
        default: return "LPR_ERR_UNKNOWN";
    }
}
