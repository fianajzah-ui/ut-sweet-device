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
typedef int EGLint; typedef unsigned int EGLBoolean;

#define EGL_SURFACE_TYPE  0x3033
#define EGL_WINDOW_BIT    0x0004
#define EGL_PBUFFER_BIT   0x0001
#define EGL_NONE          0x3038
#define EGL_TRUE          1
#define EGL_FALSE         0
#define EGL_NO_SURFACE    ((EGLSurface)0)
#define EGL_WIDTH         0x3057
#define EGL_HEIGHT        0x3056
#define EGL_CONFIG_ID     0x3028
#define FAKE_MAX 16

typedef struct { int in_use; EGLDisplay dpy; EGLConfig cfg; EGLint width; EGLint height; } FakeSurface;
static FakeSurface g_fakes[FAKE_MAX];
static int g_makecurrent_log = 0;
static int g_swap_log = 0;

static FILE *g_log; static int g_log_ready = 0;
static void ensure_log(void){
    if (g_log_ready) return; g_log_ready = 1;
    const char *p = getenv("PBUFIX2_LOG");
    if (!p || !*p) p = "/home/phablet/utroot-egl-debug/pbufix2-hook.log";
    g_log = fopen(p, "a"); if (!g_log) g_log = stderr;
}
static void plog(const char *fmt, ...) {
    ensure_log(); if (!g_log) return;
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    fprintf(g_log, "[PBUFIX2 pid=%d t=%ld.%03ld] ", (int)getpid(), (long)ts.tv_sec, (long)(ts.tv_nsec/1000000));
    va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap); fflush(g_log);
    fprintf(stderr, "[PBUFIX2 pid=%d] ", (int)getpid());
    va_list ap2; va_start(ap2, fmt); vfprintf(stderr, fmt, ap2); va_end(ap2);
}
static void *resolve_sym(const char *name, const char *lib_fallback) {
    void *s = dlsym(RTLD_NEXT, name); if (s) return s;
    const char *libs[] = {lib_fallback, "libEGL.so.1", "libEGL.so", NULL};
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
static EGLint (*real_eglGetError)(void) = NULL;
static EGLBoolean (*real_eglGetConfigAttrib)(EGLDisplay, EGLConfig, EGLint, EGLint*) = NULL;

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
    if (!real_eglGetError) real_eglGetError = (EGLint (*)(void))resolve_sym("eglGetError","libEGL.so.1");
    if (!real_eglGetConfigAttrib) real_eglGetConfigAttrib = (EGLBoolean (*)(EGLDisplay,EGLConfig,EGLint,EGLint*))resolve_sym("eglGetConfigAttrib","libEGL.so.1");
}

static FakeSurface *find_fake(EGLSurface s) {
    for (int i = 0; i < FAKE_MAX; i++) if (g_fakes[i].in_use && (EGLSurface)&g_fakes[i] == s) return &g_fakes[i];
    return NULL;
}
static void log_attribs(const EGLint *attribs) {
    if (!attribs) return;
    for (const EGLint *p = attribs; *p != EGL_NONE; p += 2) {
        plog("  attr 0x%x = 0x%x\n", (unsigned)p[0], (unsigned)p[1]);
        if (p > attribs + 64) { plog("  (trunc)\n"); break; }
    }
}

EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint *attribs, EGLConfig *cfgs,
                           EGLint config_size, EGLint *num_config) {
    ensure_real();
    if (!real_eglChooseConfig) { if (num_config) *num_config = 0; return EGL_FALSE; }
    plog("eglChooseConfig dpy=%p config_size=%d\n", (void*)dpy, (int)config_size);
    log_attribs(attribs);
    EGLBoolean ret = real_eglChooseConfig(dpy, attribs, cfgs, config_size, num_config);
    EGLint got = (num_config ? *num_config : -1);
    plog("eglChooseConfig -> %d ncfg=%d\n", (int)ret, (int)got);

    EGLint st = 0; int st_pos = -1; int count = 0;
    if (attribs) {
        for (const EGLint *p = attribs; *p != EGL_NONE; p += 2) { count += 2; if (p[0] == EGL_SURFACE_TYPE) { st = p[1]; st_pos = (int)(p-attribs); } }
    }
    if (got == 0 && (st & EGL_PBUFFER_BIT) && st_pos >= 0) {
        plog("RETRY: PBUFFER request got 0, retrying with WINDOW_BIT\n");
        EGLint *mod = (EGLint*)calloc((size_t)count + 2, sizeof(EGLint));
        if (!mod) return ret;
        for (int i=0;i<count;i++) mod[i]=attribs[i];
        mod[st_pos+1] = EGL_WINDOW_BIT;
        mod[count] = EGL_NONE;
        EGLBoolean ret2 = real_eglChooseConfig(dpy, mod, cfgs, config_size, num_config);
        EGLint got2 = (num_config ? *num_config : -1);
        plog("RETRY result -> %d ncfg=%d (SURFACE_TYPE 0x%x -> 0x%x)\n", (int)ret2, (int)got2, (unsigned)st, (unsigned)EGL_WINDOW_BIT);
        free(mod);
        return ret2;
    }
    return ret;
}

EGLSurface eglCreatePbufferSurface(EGLDisplay dpy, EGLConfig cfg, const EGLint *attribs) {
    ensure_real();
    if (!real_eglCreatePbufferSurface) return EGL_NO_SURFACE;
    EGLint id = -1; if (cfg && real_eglGetConfigAttrib) real_eglGetConfigAttrib(dpy, cfg, EGL_CONFIG_ID, &id);
    EGLSurface surf = real_eglCreatePbufferSurface(dpy, cfg, attribs);
    if (surf != EGL_NO_SURFACE) {
        plog("eglCreatePbufferSurface(cfg_id=%d) -> %p (native OK)\n", (int)id, (void*)surf);
        return surf;
    }
    EGLint err = real_eglGetError ? real_eglGetError() : -1;
    plog("eglCreatePbufferSurface(cfg_id=%d) -> NULL err=0x%x\n", (int)id, (unsigned)err);

    int slot = -1; for (int i=0;i<FAKE_MAX;i++) if (!g_fakes[i].in_use) { slot=i; break; }
    if (slot < 0) { plog("FAKE table full, returning NULL\n"); return EGL_NO_SURFACE; }
    EGLint w=1,h=1;
    if (attribs) { for (const EGLint *p=attribs; *p!=EGL_NONE; p+=2){ if(p[0]==EGL_WIDTH) w=p[1]; if(p[0]==EGL_HEIGHT) h=p[1]; } }
    FakeSurface *fs = &g_fakes[slot]; memset(fs,0,sizeof(*fs));
    fs->in_use=1; fs->dpy=dpy; fs->cfg=cfg; fs->width=w; fs->height=h;
    plog("FAKE surface allocated: slot=%d ptr=%p cfg_id=%d %dx%d\n", slot, (void*)fs, (int)id, (int)w, (int)h);
    return (EGLSurface)fs;
}

EGLBoolean eglMakeCurrent(EGLDisplay dpy, EGLSurface draw, EGLSurface read, EGLContext ctx) {
    ensure_real(); if (!real_eglMakeCurrent) return EGL_FALSE;
    FakeSurface *fd = draw ? find_fake(draw) : NULL;
    FakeSurface *fr = read ? find_fake(read) : NULL;
    if (fd || fr) {
        if (g_makecurrent_log < 20) {
            plog("eglMakeCurrent: fake draw=%p read=%p -> surfaceless (ctx=%p)\n", (void*)draw, (void*)read, (void*)ctx);
            g_makecurrent_log++;
        }
        EGLBoolean ret = real_eglMakeCurrent(dpy, fd ? EGL_NO_SURFACE : draw, fr ? EGL_NO_SURFACE : read, ctx);
        if (!ret && g_makecurrent_log <= 20) {
            EGLint err = real_eglGetError ? real_eglGetError() : -1;
            plog("eglMakeCurrent(surfaceless) -> 0 err=0x%x\n", (unsigned)err);
        }
        return ret;
    }
    return real_eglMakeCurrent(dpy, draw, read, ctx);
}

EGLBoolean eglDestroySurface(EGLDisplay dpy, EGLSurface surf) {
    ensure_real();
    FakeSurface *fs = surf ? find_fake(surf) : NULL;
    if (fs) { plog("eglDestroySurface(fake %p) -> freeing\n", (void*)fs); fs->in_use=0; return EGL_TRUE; }
    if (!real_eglDestroySurface) return EGL_FALSE;
    return real_eglDestroySurface(dpy, surf);
}

EGLBoolean eglQuerySurface(EGLDisplay dpy, EGLSurface surf, EGLint attr, EGLint *value) {
    ensure_real();
    FakeSurface *fs = surf ? find_fake(surf) : NULL;
    if (fs) {
        if (attr == EGL_WIDTH)  { if (value) *value = fs->width;  return EGL_TRUE; }
        if (attr == EGL_HEIGHT) { if (value) *value = fs->height; return EGL_TRUE; }
        if (value) *value = 0; return EGL_TRUE;
    }
    if (!real_eglQuerySurface) return EGL_FALSE;
    return real_eglQuerySurface(dpy, surf, attr, value);
}

EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surf) {
    ensure_real();
    FakeSurface *fs = surf ? find_fake(surf) : NULL;
    if (fs) return EGL_TRUE;
    if (!real_eglSwapBuffers) return EGL_FALSE;
    EGLBoolean ret = real_eglSwapBuffers(dpy, surf);
    if (g_swap_log < 10) { plog("eglSwapBuffers(surf=%p) -> %d\n", (void*)surf, (int)ret); g_swap_log++; }
    return ret;
}

EGLBoolean eglBindTexImage(EGLDisplay dpy, EGLSurface surf, EGLint buffer) {
    ensure_real(); if (surf && find_fake(surf)) return EGL_TRUE; if (!real_eglBindTexImage) return EGL_FALSE; return real_eglBindTexImage(dpy,surf,buffer);
}
EGLBoolean eglReleaseTexImage(EGLDisplay dpy, EGLSurface surf, EGLint buffer) {
    ensure_real(); if (surf && find_fake(surf)) return EGL_TRUE; if (!real_eglReleaseTexImage) return EGL_FALSE; return real_eglReleaseTexImage(dpy,surf,buffer);
}

EGLSurface eglCreateWindowSurface(EGLDisplay dpy, EGLConfig cfg, EGLNativeWindowType win, const EGLint *attribs) {
    ensure_real(); if (!real_eglCreateWindowSurface) return EGL_NO_SURFACE;
    EGLint id = -1; if (cfg && real_eglGetConfigAttrib) real_eglGetConfigAttrib(dpy, cfg, EGL_CONFIG_ID, &id);
    EGLSurface surf = real_eglCreateWindowSurface(dpy, cfg, win, attribs);
    plog("eglCreateWindowSurface(cfg_id=%d win=%p) -> %p\n", (int)id, (void*)win, (void*)surf);
    return surf;
}
