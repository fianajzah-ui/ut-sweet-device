#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

typedef void *EGLDisplay; typedef void *EGLConfig; typedef void *EGLSurface;
typedef void *EGLNativeWindowType; typedef int EGLint; typedef unsigned int EGLBoolean;

#define EGL_SURFACE_TYPE  0x3033
#define EGL_WINDOW_BIT    0x0004
#define EGL_PBUFFER_BIT   0x0001
#define EGL_NONE          0x3038
#define EGL_FALSE         0
#define EGL_NO_SURFACE    ((EGLSurface)0)
#define EGL_WIDTH         0x3057
#define EGL_HEIGHT        0x3056

static FILE *g_log; static int g_log_ready = 0;
static void ensure_log(void){
    if (g_log_ready) return; g_log_ready = 1;
    const char *p = getenv("PBUFFERFIX_LOG");
    if (!p || !*p) p = "/home/phablet/utroot-egl-debug/pbufferfix-hook.log";
    g_log = fopen(p, "a"); if (!g_log) g_log = stderr;
}
static void plog(const char *fmt, ...) {
    ensure_log(); if (!g_log) return;
    struct timespec ts; clock_gettime(CLOCK_REALTIME, &ts);
    fprintf(g_log, "[PBFIX pid=%d t=%ld.%03ld] ", (int)getpid(), (long)ts.tv_sec, (long)(ts.tv_nsec/1000000));
    va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap); fflush(g_log);
    fprintf(stderr, "[PBFIX pid=%d] ", (int)getpid());
    va_list ap2; va_start(ap2, fmt); vfprintf(stderr, fmt, ap2); va_end(ap2);
}
static void *resolve_sym(const char *name, const char *lib_fallback) {
    void *s = dlsym(RTLD_NEXT, name);
    if (s) return s;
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
static EGLBoolean (*real_eglSwapBuffers)(EGLDisplay, EGLSurface) = NULL;
static EGLint (*real_eglGetError)(void) = NULL;
static void ensure_real(void){
    if (!real_eglChooseConfig) real_eglChooseConfig = (EGLBoolean (*)(EGLDisplay,const EGLint*,EGLConfig*,EGLint,EGLint*))resolve_sym("eglChooseConfig","libEGL.so.1");
    if (!real_eglCreatePbufferSurface) real_eglCreatePbufferSurface = (EGLSurface (*)(EGLDisplay,EGLConfig,const EGLint*))resolve_sym("eglCreatePbufferSurface","libEGL.so.1");
    if (!real_eglCreateWindowSurface) real_eglCreateWindowSurface = (EGLSurface (*)(EGLDisplay,EGLConfig,EGLNativeWindowType,const EGLint*))resolve_sym("eglCreateWindowSurface","libEGL.so.1");
    if (!real_eglSwapBuffers) real_eglSwapBuffers = (EGLBoolean (*)(EGLDisplay,EGLSurface))resolve_sym("eglSwapBuffers","libEGL.so.1");
    if (!real_eglGetError) real_eglGetError = (EGLint (*)(void))resolve_sym("eglGetError","libEGL.so.1");
}

static void log_attribs(const EGLint *attribs) {
    if (!attribs) { plog("  attribs=(null)\n"); return; }
    for (const EGLint *p = attribs; *p != EGL_NONE; p += 2) {
        plog("  attr 0x%x = 0x%x (%d)\n", (unsigned)p[0], (unsigned)p[1], (int)p[1]);
        if (p > attribs + 64) { plog("  (trunc)\n"); break; }
    }
}

EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint *attribs, EGLConfig *cfgs,
                           EGLint config_size, EGLint *num_config) {
    ensure_real();
    if (!real_eglChooseConfig) { if (num_config) *num_config = 0; return EGL_FALSE; }

    EGLint buf[128]; int n=0; int has_pbuffer = 0;
    if (attribs) {
        while (n < 126) {
            buf[n] = attribs[n];
            if (attribs[n] == EGL_NONE) { n++; break; }
            if (attribs[n] == EGL_SURFACE_TYPE && (attribs[n+1] & EGL_PBUFFER_BIT)) has_pbuffer = 1;
            buf[n+1] = attribs[n+1];
            n += 2;
        }
        if (n >= 126) return real_eglChooseConfig(dpy, attribs, cfgs, config_size, num_config);
    } else { buf[0]=EGL_NONE; n=1; }

    plog("eglChooseConfig dpy=%p config_size=%d has_pbuffer=%d\n", (void*)dpy, (int)config_size, has_pbuffer);
    log_attribs(attribs);
    EGLBoolean ret = real_eglChooseConfig(dpy, attribs, cfgs, config_size, num_config);
    EGLint got = (num_config ? *num_config : -1);
    plog("eglChooseConfig -> ret=%d ncfg=%d\n", (int)ret, (int)got);

    if (has_pbuffer && ret && got == 0) {
        EGLint buf2[128]; for (int i=0;i<n && i<128;i++) buf2[i]=buf[i];
        for (int i=0; i+1 < n-1; i+=2) {
            if (buf2[i] == EGL_SURFACE_TYPE) {
                EGLint old = buf2[i+1];
                EGLint neu = (old & ~EGL_PBUFFER_BIT);
                if (neu == 0) neu = EGL_WINDOW_BIT;
                buf2[i+1] = neu;
                plog("retry: SURFACE_TYPE 0x%x -> 0x%x\n", (unsigned)old, (unsigned)neu);
            }
        }
        EGLBoolean ret2 = real_eglChooseConfig(dpy, buf2, cfgs, config_size, num_config);
        EGLint got2 = (num_config ? *num_config : -1);
        plog("retry result -> ret=%d ncfg=%d\n", (int)ret2, (int)got2);
        return ret2;
    }
    return ret;
}

EGLSurface eglCreatePbufferSurface(EGLDisplay dpy, EGLConfig cfg, const EGLint *attribs) {
    ensure_real();
    if (!real_eglCreatePbufferSurface) return EGL_NO_SURFACE;
    plog("eglCreatePbufferSurface dpy=%p cfg=%p\n", (void*)dpy, (void*)cfg);
    log_attribs(attribs);
    EGLSurface s = real_eglCreatePbufferSurface(dpy, cfg, attribs);
    EGLint err = real_eglGetError ? real_eglGetError() : -1;
    plog("eglCreatePbufferSurface -> %p eglGetError=0x%x\n", (void*)s, (unsigned)err);
    return s;
}

EGLSurface eglCreateWindowSurface(EGLDisplay dpy, EGLConfig cfg, EGLNativeWindowType win, const EGLint *attribs) {
    ensure_real();
    if (!real_eglCreateWindowSurface) return EGL_NO_SURFACE;
    plog("eglCreateWindowSurface dpy=%p cfg=%p win=%p\n", (void*)dpy, (void*)cfg, (void*)win);
    EGLSurface s = real_eglCreateWindowSurface(dpy, cfg, win, attribs);
    EGLint err = real_eglGetError ? real_eglGetError() : -1;
    plog("eglCreateWindowSurface -> %p eglGetError=0x%x\n", (void*)s, (unsigned)err);
    return s;
}

static int swap_count = 0;
EGLBoolean eglSwapBuffers(EGLDisplay dpy, EGLSurface surf) {
    ensure_real();
    if (!real_eglSwapBuffers) return EGL_FALSE;
    EGLBoolean r = real_eglSwapBuffers(dpy, surf);
    if (swap_count < 20 || (swap_count % 100 == 0)) {
        EGLint err = real_eglGetError ? real_eglGetError() : -1;
        plog("eglSwapBuffers dpy=%p surf=%p -> %d err=0x%x (count=%d)\n", (void*)dpy, (void*)surf, (int)r, (unsigned)err, swap_count);
    }
    swap_count++;
    return r;
}
