#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef void *EGLDisplay;
typedef void *EGLConfig;
typedef int   EGLint;
typedef unsigned int EGLBoolean;

#define EGL_SURFACE_TYPE  0x3033
#define EGL_WINDOW_BIT    0x0004
#define EGL_PBUFFER_BIT   0x0001
#define EGL_NONE          0x3038
#define EGL_FALSE         0

static FILE *g_log; static int g_log_ready = 0;
static void ensure_log(void){
    if (g_log_ready) return; g_log_ready = 1;
    const char *p = getenv("PBUFFERFIX_LOG");
    if (!p || !*p) p = "/home/phablet/utroot-egl-debug/pbufferfix-hook.log";
    g_log = fopen(p, "a"); if (!g_log) g_log = stderr;
}
static void plog(const char *fmt, ...) {
    ensure_log(); if (!g_log) return;
    va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap); fflush(g_log);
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
static void ensure_real(void){
    if (!real_eglChooseConfig) real_eglChooseConfig = (EGLBoolean (*)(EGLDisplay,const EGLint*,EGLConfig*,EGLint,EGLint*))resolve_sym("eglChooseConfig", "libEGL.so.1");
}

EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint *attribs, EGLConfig *cfgs,
                           EGLint config_size, EGLint *num_config) {
    ensure_real();
    if (!real_eglChooseConfig) { if (num_config) *num_config = 0; return EGL_FALSE; }

    /* copy attribs so we can modify */
    EGLint buf[128]; int n=0; int has_pbuffer = 0;
    if (attribs) {
        while (n < 126) {
            buf[n] = attribs[n];
            if (attribs[n] == EGL_NONE) { n++; break; }
            /* key,value */
            EGLint key = attribs[n]; EGLint val = attribs[n+1];
            if (key == EGL_SURFACE_TYPE && (val & EGL_PBUFFER_BIT)) has_pbuffer = 1;
            buf[n+1] = val;
            n += 2;
            if (n > 120) { /* copy rest safely */ break; }
        }
        if (n >= 126) { /* fallback: pass through */ return real_eglChooseConfig(dpy, attribs, cfgs, config_size, num_config); }
    }

    EGLBoolean ret = real_eglChooseConfig(dpy, attribs, cfgs, config_size, num_config);
    EGLint got = (num_config ? *num_config : -1);
    if (has_pbuffer) {
        plog("[PBFIX] eglChooseConfig pbuffer req config_size=%d -> ret=%d ncfg=%d\n", (int)config_size, (int)ret, (int)got);
    }
    if (has_pbuffer && ret && got == 0) {
        /* retry: replace PBUFFER_BIT with WINDOW_BIT (or drop pbuffer bit) */
        EGLint buf2[128]; int m=0;
        for (m=0; m<n && m<126; m++) buf2[m]=buf[m];
        for (int i=0; i+1 < m-1; i+=2) {
            if (buf2[i] == EGL_SURFACE_TYPE) {
                EGLint old = buf2[i+1];
                EGLint neu = (old & ~EGL_PBUFFER_BIT);
                if (neu == 0) neu = EGL_WINDOW_BIT;
                plog("[PBFIX] retry without PBUFFER: SURFACE_TYPE 0x%x -> 0x%x\n", (unsigned)old, (unsigned)neu);
                buf2[i+1] = neu;
            }
        }
        EGLBoolean ret2 = real_eglChooseConfig(dpy, buf2, cfgs, config_size, num_config);
        EGLint got2 = (num_config ? *num_config : -1);
        plog("[PBFIX] retry result -> ret=%d ncfg=%d\n", (int)ret2, (int)got2);
        return ret2;
    }
    return ret;
}
