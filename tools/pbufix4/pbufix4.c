#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

typedef void *EGLDisplay; typedef void *EGLConfig; typedef void *EGLSurface;
typedef void *EGLContext; typedef void *EGLNativeWindowType;
typedef int EGLint; typedef unsigned int EGLBoolean; typedef unsigned int GLenum;
typedef unsigned char GLubyte; typedef int GLint;
typedef void (*__eglMustCastToProperFunctionPointerType)(void);

#define EGL_SURFACE_TYPE  0x3033
#define EGL_WINDOW_BIT    0x0004
#define EGL_PBUFFER_BIT   0x0001
#define EGL_NONE          0x3038
#define EGL_TRUE          1
#define EGL_FALSE         0
#define EGL_NO_SURFACE    ((EGLSurface)0)
#define EGL_NO_CONTEXT    ((EGLContext)0)
#define EGL_WIDTH         0x3057
#define EGL_HEIGHT        0x3056
#define EGL_CONFIG_ID     0x3028
#define GL_RGBA           0x1908
#define GL_UNSIGNED_BYTE  0x1401
#define FAKE_MAX 16

typedef struct { int in_use; EGLDisplay dpy; EGLConfig cfg; EGLint width; EGLint height; } FakeSurface;
static FakeSurface g_fakes[FAKE_MAX];
static int g_makecurrent_log = 0;
static int g_swap_log = 0;
static int g_swap_count = 0;
static int g_getproc_log = 0;
static int g_ctx_log = 0;
static double g_first_swap_time = 0;
static double g_last_swap_time = 0;

static FILE *g_log; static int g_log_ready = 0;
static void ensure_log(void){
    if (g_log_ready) return; g_log_ready = 1;
    const char *p = getenv("PBUFIX4_LOG");
    if (!p || !*p) p = "/home/phablet/utroot-egl-debug/pbufix4-hook.log";
    g_log = fopen(p, "a"); if (!g_log) g_log = stderr;
}
static void plog(const char *fmt, ...) {
    ensure_log(); if (!g_log) return;
    va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap); fflush(g_log);
    va_list ap2; va_start(ap2, fmt); vfprintf(stderr, fmt, ap2); va_end(ap2);
}
static double now_mono(void){ struct timespec ts; clock_gettime(CLOCK_MONOTONIC,&ts); return ts.tv_sec + ts.tv_nsec/1e9; }
static void *resolve_sym(const char *name, const char *lib_fallback) {
    void *s = dlsym(RTLD_NEXT, name); if (s) return s;
    const char *libs[] = {lib_fallback, "libEGL.so.1", "libEGL.so", "libGLESv2.so.2", "libGLESv2.so", NULL};
    for (int i=0; libs[i]; i++) {
        void *h = dlopen(libs[i], RTLD_LAZY | RTLD_NOLOAD);
        if (!h) h = dlopen(libs[i], RTLD_LAZY);
        if (h) { s = dlsym(h, name); if (s) return s; }
    }
    return NULL;
}

static EGLBoolean (*real_eglChooseConfig)(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*) = NULL;
static EGLSurface (*real_eglCreatePbufferSurface)(EGLDisplay, EGLConfig, const EGLint*) = NULL;
static EGLSurface (*real_eglCreateWindowSurface)(EGLDisplay, EGLConfig, EGLNativeWindowType, const EGLint*) = NULL;
static EGLBoolean (*real_eglMakeCurrent)(EGLDisplay, EGLSurface, EGLSurface, EGLContext) = NULL;
static EGLBoolean (*real_eglDestroySurface)(EGLDisplay, EGLSurface) = NULL;
static EGLBoolean (*real_eglQuerySurface)(EGLDisplay, EGLSurface, EGLint, EGLint*) = NULL;
static EGLBoolean (*real_eglSwapBuffers)(EGLDisplay, EGLSurface) = NULL;
static EGLBoolean (*real_eglBindTexImage)(EGLDisplay, EGLSurface, EGLint) = NULL;
static EGLBoolean (*real_eglReleaseTexImage)(EGLDisplay, EGLSurface, EGLint) = NULL;
static EGLContext (*real_eglCreateContext)(EGLDisplay, EGLConfig, EGLContext, const EGLint*) = NULL;
static EGLBoolean (*real_eglDestroyContext)(EGLDisplay, EGLContext) = NULL;
static EGLint (*real_eglGetError)(void) = NULL;
static EGLBoolean (*real_eglGetConfigAttrib)(EGLDisplay, EGLConfig, EGLint, EGLint*) = NULL;
static __eglMustCastToProperFunctionPointerType (*real_eglGetProcAddress)(const char*) = NULL;
static void (*real_glReadPixels)(GLint, GLint, GLint, GLint, GLenum, GLenum, void*) = NULL;
static GLenum (*real_glGetError)(void) = NULL;

static void ensure_real(void) {
    if (!real_eglChooseConfig) real_eglChooseConfig = (EGLBoolean (*)(EGLDisplay,const EGLint*,EGLConfig*,EGLint,EGLint*))resolve_sym("eglChooseConfig","libEGL.so.1");
    if (!real_eglCreatePbufferSurface) real_eglCreatePbufferSurface = (EGLSurface (*)(EGLDisplay,EGLConfig,const EGLint*))resolve_sym("eglCreatePbufferSurface","libEGL.so.1");
    if (!real_eglCreateWindowSurface) real_eglCreateWindowSurface = (EGLSurface (*)(EGLDisplay,EGLConfig,EGLNativeWindowType,const EGLint*))resolve_sym("eglCreateWindowSurface","libEGL.so.1");
    if (!real_eglMakeCurrent) real_eglMakeCurrent = (EGLBoolean (*)(EGLDisplay,EGLSurface,EGLSurface,EGLContext))resolve_sym("eglMakeCurrent","libEGL.so.1");
    if (!real_eglDestroySurface) real_eglDestroySurface = (EGLBoolean (*)(EGLDisplay,EGLSurface))resolve_sym("eglDestroySurface","libEGL.so.1");
    if (!real_eglQuerySurface) real_eglQuerySurface = (EGLBoolean (*)(EGLDisplay,EGLSurface,EGLint,EGLint*))resolve_sym("eglQuerySurface","libEGL.so.1");
    if (!real_eglSwapBuffers) real_eglSwapBuffers = (EGLBoolean (*)(EGLDisplay,EGLSurface))resolve_sym("eglSwapBuffers","libEGL.so.1");
    if (!real_eglBindTexImage) real_eglBindTexImage = (EGLBoolean (*)(EGLDisplay,EGLSurface,EGLint))resolve_sym("eglBindTexImage","libEGL.so.1");
    if (!real_eglReleaseTexImage) real_eglReleaseTexImage = (EGLBoolean (*)(EGLDisplay,EGLSurface,EGLint))resolve_sym("eglReleaseTexImage","libEGL.so.1");
    if (!real_eglCreateContext) real_eglCreateContext = (EGLContext (*)(EGLDisplay,EGLConfig,EGLContext,const EGLint*))resolve_sym("eglCreateContext","libEGL.so.1");
    if (!real_eglDestroyContext) real_eglDestroyContext = (EGLBoolean (*)(EGLDisplay,EGLContext))resolve_sym("eglDestroyContext","libEGL.so.1");
    if (!real_eglGetError) real_eglGetError = (EGLint (*)(void))resolve_sym("eglGetError","libEGL.so.1");
    if (!real_eglGetConfigAttrib) real_eglGetConfigAttrib = (EGLBoolean (*)(EGLDisplay,EGLConfig,EGLint,EGLint*))resolve_sym("eglGetConfigAttrib","libEGL.so.1");
    if (!real_eglGetProcAddress) real_eglGetProcAddress = (__eglMustCastToProperFunctionPointerType (*)(const char*))resolve_sym("eglGetProcAddress","libEGL.so.1");
    if (!real_glReadPixels) real_glReadPixels = (void (*)(GLint,GLint,GLint,GLint,GLenum,GLenum,void*))resolve_sym("glReadPixels","libGLESv2.so.2");
    if (!real_glGetError) real_glGetError = (GLenum (*)(void))resolve_sym("glGetError","libGLESv2.so.2");
}
static FakeSurface *find_fake(EGLSurface s) { for (int i = 0; i < FAKE_MAX; i++) if (g_fakes[i].in_use && (EGLSurface)&g_fakes[i] == s) return &g_fakes[i]; return NULL; }
static void print_attribs(const EGLint *attribs) { if (!attribs) return; for (const EGLint *p = attribs; *p != EGL_NONE; p += 2) { plog("[PBUFIX4 pid=%d]   attr 0x%x = 0x%x\n", getpid(), (unsigned)p[0], (unsigned)p[1]); if (p > attribs + 64) { plog("[PBUFIX4 pid=%d]   (trunc)\n", getpid()); break; } } }

/* forward decls */
EGLBoolean eglChooseConfig(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*);
EGLSurface eglCreatePbufferSurface(EGLDisplay, EGLConfig, const EGLint*);
EGLSurface eglCreateWindowSurface(EGLDisplay, EGLConfig, EGLNativeWindowType, const EGLint*);
EGLBoolean eglMakeCurrent(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
EGLBoolean eglDestroySurface(EGLDisplay, EGLSurface);
EGLBoolean eglQuerySurface(EGLDisplay, EGLSurface, EGLint, EGLint*);
EGLBoolean eglSwapBuffers(EGLDisplay, EGLSurface);
EGLBoolean eglBindTexImage(EGLDisplay, EGLSurface, EGLint);
EGLBoolean eglReleaseTexImage(EGLDisplay, EGLSurface, EGLint);
EGLContext eglCreateContext(EGLDisplay, EGLConfig, EGLContext, const EGLint*);
EGLBoolean eglDestroyContext(EGLDisplay, EGLContext);

__eglMustCastToProperFunctionPointerType eglGetProcAddress(const char *procname) {
    ensure_real(); if (!real_eglGetProcAddress) return NULL;
    __eglMustCastToProperFunctionPointerType real_ptr = real_eglGetProcAddress(procname);
    __eglMustCastToProperFunctionPointerType ret = real_ptr;
    if (procname && strncmp(procname, "egl", 3) == 0 && g_getproc_log < 100) {
        plog("[PBUFIX4 pid=%d] eglGetProcAddress(%s) real=%p\n", getpid(), procname, (void*)real_ptr);
        g_getproc_log++;
    }
    if (procname) {
        if (strcmp(procname, "eglMakeCurrent") == 0) ret = (__eglMustCastToProperFunctionPointerType)eglMakeCurrent;
        else if (strcmp(procname, "eglDestroySurface") == 0) ret = (__eglMustCastToProperFunctionPointerType)eglDestroySurface;
        else if (strcmp(procname, "eglQuerySurface") == 0) ret = (__eglMustCastToProperFunctionPointerType)eglQuerySurface;
        else if (strcmp(procname, "eglSwapBuffers") == 0) ret = (__eglMustCastToProperFunctionPointerType)eglSwapBuffers;
        else if (strcmp(procname, "eglBindTexImage") == 0) ret = (__eglMustCastToProperFunctionPointerType)eglBindTexImage;
        else if (strcmp(procname, "eglReleaseTexImage") == 0) ret = (__eglMustCastToProperFunctionPointerType)eglReleaseTexImage;
        else if (strcmp(procname, "eglCreatePbufferSurface") == 0) ret = (__eglMustCastToProperFunctionPointerType)eglCreatePbufferSurface;
        else if (strcmp(procname, "eglCreateWindowSurface") == 0) ret = (__eglMustCastToProperFunctionPointerType)eglCreateWindowSurface;
        else if (strcmp(procname, "eglChooseConfig") == 0) ret = (__eglMustCastToProperFunctionPointerType)eglChooseConfig;
        else if (strcmp(procname, "eglCreateContext") == 0) ret = (__eglMustCastToProperFunctionPointerType)eglCreateContext;
        else if (strcmp(procname, "eglDestroyContext") == 0) ret = (__eglMustCastToProperFunctionPointerType)eglDestroyContext;
        if (ret != real_ptr && g_getproc_log <= 101) plog("[PBUFIX4 pid=%d] eglGetProcAddress(%s) -> WRAPPED\n", getpid(), procname);
    }
    return ret;
}

EGLContext eglCreateContext(EGLDisplay dpy, EGLConfig cfg, EGLContext share, const EGLint *attribs) {
    ensure_real(); if (!real_eglCreateContext) return EGL_NO_CONTEXT;
    EGLContext ctx = real_eglCreateContext(dpy, cfg, share, attribs);
    if (g_ctx_log < 20) { EGLint id=-1; if (cfg && real_eglGetConfigAttrib) real_eglGetConfigAttrib(dpy,cfg,EGL_CONFIG_ID,&id); plog("[PBUFIX4 pid=%d] eglCreateContext(cfg_id=%d share=%p) -> %p\n", getpid(), (int)id, (void*)share, (void*)ctx); g_ctx_log++; }
    return ctx;
}
EGLBoolean eglDestroyContext(EGLDisplay dpy, EGLContext ctx) {
    ensure_real(); if (!real_eglDestroyContext) return EGL_FALSE;
    EGLBoolean ret = real_eglDestroyContext(dpy, ctx);
    if (g_ctx_log < 40) { plog("[PBUFIX4 pid=%d] eglDestroyContext(ctx=%p) -> %d\n", getpid(), (void*)ctx, (int)ret); g_ctx_log++; }
    return ret;
}

EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint *attribs, EGLConfig *cfgs, EGLint config_size, EGLint *num_config) {
    ensure_real(); if (!real_eglChooseConfig) { if (num_config) *num_config=0; return EGL_FALSE; }
    plog("[PBUFIX4 pid=%d] eglChooseConfig dpy=%p config_size=%d\n", getpid(), (void*)dpy, (int)config_size);
    print_attribs(attribs);
    EGLBoolean ret = real_eglChooseConfig(dpy, attribs, cfgs, config_size, num_config);
    EGLint got = (num_config ? *num_config : -1);
    plog("[PBUFIX4 pid=%d] eglChooseConfig -> %d ncfg=%d\n", getpid(), (int)ret, (int)got);
    EGLint st = 0; int st_pos = -1; int count = 0;
    if (attribs) { for (const EGLint *p = attribs; *p != EGL_NONE; p += 2) { count += 2; if (p[0] == EGL_SURFACE_TYPE) { st = p[1]; st_pos = (int)(p-attribs); } } }
    if (got == 0 && (st & EGL_PBUFFER_BIT) && st_pos >= 0) {
        plog("[PBUFIX4 pid=%d] RETRY: PBUFFER request got 0, retrying with WINDOW_BIT\n", getpid());
        EGLint *mod = (EGLint*)calloc((size_t)count + 2, sizeof(EGLint));
        if (!mod) return ret;
        for (int i=0;i<count;i++) mod[i]=attribs[i]; mod[st_pos+1] = EGL_WINDOW_BIT; mod[count] = EGL_NONE;
        EGLBoolean ret2 = real_eglChooseConfig(dpy, mod, cfgs, config_size, num_config);
        EGLint got2 = (num_config ? *num_config : -1);
        plog("[PBUFIX4 pid=%d] RETRY result -> %d ncfg=%d (SURFACE_TYPE 0x%x -> 0x%x)\n", getpid(), (int)ret2, (int)got2, (unsigned)st, (unsigned)EGL_WINDOW_BIT);
        free(mod); return ret2;
    }
    return ret;
}

EGLSurface eglCreatePbufferSurface(EGLDisplay dpy, EGLConfig cfg, const EGLint *attribs) {
    ensure_real(); if (!real_eglCreatePbufferSurface) return EGL_NO_SURFACE;
    EGLint id = -1; if (cfg && real_eglGetConfigAttrib) real_eglGetConfigAttrib(dpy, cfg, EGL_CONFIG_ID, &id);
    EGLSurface surf = real_eglCreatePbufferSurface(dpy, cfg, attribs);
    if (surf != EGL_NO_SURFACE) { plog("[PBUFIX4 pid=%d] eglCreatePbufferSurface(cfg_id=%d) -> %p (native OK)\n", getpid(), (int)id, (void*)surf); return surf; }
    EGLint err = real_eglGetError ? real_eglGetError() : -1;
    plog("[PBUFIX4 pid=%d] eglCreatePbufferSurface(cfg_id=%d) -> NULL err=0x%x\n", getpid(), (int)id, (unsigned)err);
    int slot = -1; for (int i=0;i<FAKE_MAX;i++) if (!g_fakes[i].in_use) { slot=i; break; }
    if (slot < 0) { plog("[PBUFIX4 pid=%d] FAKE table full, returning NULL\n", getpid()); return EGL_NO_SURFACE; }
    EGLint w=1,h=1; if (attribs) { for (const EGLint *p=attribs; *p!=EGL_NONE; p+=2){ if(p[0]==EGL_WIDTH) w=p[1]; if(p[0]==EGL_HEIGHT) h=p[1]; } }
    FakeSurface *fs = &g_fakes[slot]; memset(fs,0,sizeof(*fs)); fs->in_use=1; fs->dpy=dpy; fs->cfg=cfg; fs->width=w; fs->height=h;
    plog("[PBUFIX4 pid=%d] FAKE surface allocated: slot=%d ptr=%p cfg_id=%d %dx%d\n", getpid(), slot, (void*)fs, (int)id, (int)w, (int)h);
    return (EGLSurface)fs;
}

EGLBoolean eglMakeCurrent(EGLDisplay dpy, EGLSurface draw, EGLSurface read, EGLContext ctx) {
    ensure_real(); if (!real_eglMakeCurrent) return EGL_FALSE;
    int is_fake_draw = (draw && find_fake(draw)) ? 1 : 0;
    int is_fake_read = (read && find_fake(read)) ? 1 : 0;
    EGLSurface real_draw = is_fake_draw ? EGL_NO_SURFACE : draw;
    EGLSurface real_read = is_fake_read ? EGL_NO_SURFACE : read;
    if (g_makecurrent_log < 30) { plog("[PBUFIX4 pid=%d] eglMakeCurrent(draw=%p read=%p ctx=%p) fake_d=%d fake_r=%d\n", getpid(), (void*)draw, (void*)read, (void*)ctx, is_fake_draw, is_fake_read); g_makecurrent_log++; }
    EGLBoolean ret = real_eglMakeCurrent(dpy, real_draw, real_read, ctx);
    if (g_makecurrent_log <= 31) { EGLint err = ret ? 0 : (real_eglGetError ? real_eglGetError() : -1); plog("[PBUFIX4 pid=%d] eglMakeCurrent -> %d err=0x%x (used real draw=%p read=%p)\n", getpid(), (int)ret, (unsigned)err, (void*)real_draw, (void*)real_read); g_makecurrent_log++; }
    return ret;
}

EGLBoolean eglDestroySurface(EGLDisplay dpy, EGLSurface surf) {
    ensure_real(); FakeSurface *fs = surf ? find_fake(surf) : NULL;
    if (fs) { plog("[PBUFIX4 pid=%d] eglDestroySurface(fake %p) -> freeing\n", getpid(), (void*)fs); fs->in_use=0; return EGL_TRUE; }
    if (!real_eglDestroySurface) return EGL_FALSE; return real_eglDestroySurface(dpy, surf);
}
EGLBoolean eglQuerySurface(EGLDisplay dpy, EGLSurface surf, EGLint attr, EGLint *value) {
    ensure_real(); FakeSurface *fs = surf ? find_fake(surf) : NULL;
    if (fs) { if (attr == EGL_WIDTH) { if(value)*value=fs->width; return EGL_TRUE; } if (attr == EGL_HEIGHT) { if(value)*value=fs->height; return EGL_TRUE; } if(value)*value=0; return EGL_TRUE; }
    if (!real_eglQuerySurface) return EGL_FALSE; return real_eglQuerySurface(dpy, surf, attr, value);
}

EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surf) {
    ensure_real();
    FakeSurface *fs = surf ? find_fake(surf) : NULL;
    if (fs) return EGL_TRUE;
    if (!real_eglSwapBuffers) return EGL_FALSE;
    double t = now_mono();
    g_swap_count++;
    if (g_swap_count == 1) g_first_swap_time = t;
    g_last_swap_time = t;
    double dt = (g_swap_count == 1) ? 0.0 : (t - g_first_swap_time);

    EGLint w=-1,h=-1,cid=-1,stype=-1;
    if (real_eglQuerySurface) {
        real_eglQuerySurface(dpy,surf,EGL_WIDTH,&w);
        real_eglQuerySurface(dpy,surf,EGL_HEIGHT,&h);
        real_eglQuerySurface(dpy,surf,EGL_CONFIG_ID,&cid);
        real_eglQuerySurface(dpy,surf,0x3033,&stype);
    }
    if (real_glReadPixels && w>0 && h>0) {
        GLubyte px[4]={0,0,0,0}; GLint cx=w/2, cy=h/2;
        real_glReadPixels(cx,cy,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
        plog("[PBUFIX4 pid=%d] SWAP#%d t=%.3f dt=%.3f center(%d,%d)=(%d,%d,%d,%d)\n", getpid(), g_swap_count, t, dt, (int)cx,(int)cy, px[0],px[1],px[2],px[3]);
        GLint corners[4][2] = {{0,0},{w-1,0},{0,h-1},{w-1,h-1}};
        const char *cn[4] = {"BL","BR","TL","TR"};
        for (int i=0;i<4;i++){ GLubyte cp[4]={0,0,0,0}; real_glReadPixels(corners[i][0],corners[i][1],1,1,GL_RGBA,GL_UNSIGNED_BYTE,cp); plog("[PBUFIX4 pid=%d]   corner %s(%d,%d)=(%d,%d,%d,%d)\n", getpid(), cn[i], (int)corners[i][0], (int)corners[i][1], cp[0],cp[1],cp[2],cp[3]); }
        if (real_glGetError) { GLenum gerr = real_glGetError(); if (gerr!=0) plog("[PBUFIX4 pid=%d]   glGetError after readback=0x%x\n", getpid(), (unsigned)gerr); }
    } else {
        plog("[PBUFIX4 pid=%d] SWAP#%d t=%.3f dt=%.3f (no readback w=%d h=%d glReadPixels=%p)\n", getpid(), g_swap_count, t, dt, (int)w,(int)h,(void*)real_glReadPixels);
    }
    plog("[PBUFIX4 pid=%d]   surface W=%d H=%d cfg_id=%d surf_type=0x%x\n", getpid(), (int)w,(int)h,(int)cid,(unsigned)stype);
    EGLBoolean ret = real_eglSwapBuffers(dpy, surf);
    plog("[PBUFIX4 pid=%d] SWAP#%d result -> %d\n", getpid(), g_swap_count, (int)ret);
    return ret;
}

EGLBoolean eglBindTexImage(EGLDisplay dpy, EGLSurface surf, EGLint buffer) { ensure_real(); if (surf && find_fake(surf)) return EGL_TRUE; if (!real_eglBindTexImage) return EGL_FALSE; return real_eglBindTexImage(dpy,surf,buffer); }
EGLBoolean eglReleaseTexImage(EGLDisplay dpy, EGLSurface surf, EGLint buffer) { ensure_real(); if (surf && find_fake(surf)) return EGL_TRUE; if (!real_eglReleaseTexImage) return EGL_FALSE; return real_eglReleaseTexImage(dpy,surf,buffer); }

EGLSurface eglCreateWindowSurface(EGLDisplay dpy, EGLConfig cfg, EGLNativeWindowType win, const EGLint *attribs) {
    ensure_real(); if (!real_eglCreateWindowSurface) return EGL_NO_SURFACE;
    EGLint id = -1; if (cfg && real_eglGetConfigAttrib) real_eglGetConfigAttrib(dpy, cfg, EGL_CONFIG_ID, &id);
    EGLSurface surf = real_eglCreateWindowSurface(dpy, cfg, win, attribs);
    plog("[PBUFIX4 pid=%d] eglCreateWindowSurface(cfg_id=%d win=%p) -> %p\n", getpid(), (int)id, (void*)win, (void*)surf);
    return surf;
}

__attribute__((destructor))
static void on_exit_report(void) {
    if (g_swap_count > 0) {
        plog("[PBUFIX4 pid=%d] EXIT: total_swaps=%d first_t=%.3f last_t=%.3f span=%.3fs\n", getpid(), g_swap_count, g_first_swap_time, g_last_swap_time, g_last_swap_time - g_first_swap_time);
    }
}
