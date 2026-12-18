#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

/* EGL types (avoid header dependency issues) */
typedef void *EGLDisplay;
typedef void *EGLConfig;
typedef void *EGLSurface;
typedef void *EGLNativeWindowType;
typedef int   EGLint;
typedef unsigned int EGLBoolean;

#define EGL_NATIVE_VISUAL_ID 0x302E
#define EGL_ALPHA_SIZE       0x3021
#define EGL_RED_SIZE         0x3024
#define EGL_GREEN_SIZE       0x3023
#define EGL_BLUE_SIZE        0x3022
#define EGL_CONFIG_ID        0x3028
#define EGL_NONE             0x3038
#define EGL_FALSE            0
#define ARGB8888_FOURCC 0x34325241u /* AR24 */
#define XRGB8888_FOURCC 0x34325258u /* XR24 */

static FILE *g_log;
static int g_log_ready = 0;
static int nvid_log_count = 0;

static EGLBoolean (*real_eglGetConfigAttrib)(EGLDisplay, EGLConfig, EGLint, EGLint*) = NULL;
static EGLBoolean (*real_eglChooseConfig)(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*) = NULL;
static EGLBoolean (*real_eglGetConfigs)(EGLDisplay, EGLConfig*, EGLint, EGLint*) = NULL;
static EGLSurface (*real_eglCreateWindowSurface)(EGLDisplay, EGLConfig, EGLNativeWindowType, const EGLint*) = NULL;

static void ensure_log(void){
    if (g_log_ready) return;
    g_log_ready = 1;
    const char *p = getenv("NVIDFIX_LOG");
    if (!p || !*p) p = "/home/phablet/utroot-egl-debug/nvidfix-hook.log";
    g_log = fopen(p, "a");
    if (!g_log) g_log = stderr;
}

static void plog(const char *fmt, ...) {
    ensure_log();
    if (!g_log) return;
    va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap);
    fflush(g_log);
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

static void ensure_real(void) {
    if (!real_eglGetConfigAttrib) real_eglGetConfigAttrib = (EGLBoolean (*)(EGLDisplay,EGLConfig,EGLint,EGLint*))resolve_sym("eglGetConfigAttrib", "libEGL.so.1");
    if (!real_eglChooseConfig) real_eglChooseConfig = (EGLBoolean (*)(EGLDisplay,const EGLint*,EGLConfig*,EGLint,EGLint*))resolve_sym("eglChooseConfig", "libEGL.so.1");
    if (!real_eglGetConfigs) real_eglGetConfigs = (EGLBoolean (*)(EGLDisplay,EGLConfig*,EGLint,EGLint*))resolve_sym("eglGetConfigs", "libEGL.so.1");
    if (!real_eglCreateWindowSurface) real_eglCreateWindowSurface = (EGLSurface (*)(EGLDisplay,EGLConfig,EGLNativeWindowType,const EGLint*))resolve_sym("eglCreateWindowSurface", "libEGL.so.1");
}

EGLBoolean eglGetConfigAttrib(EGLDisplay dpy, EGLConfig cfg, EGLint attr, EGLint *value) {
    ensure_real();
    if (!real_eglGetConfigAttrib) { if (value) *value = 0; return EGL_FALSE; }
    EGLBoolean ret = real_eglGetConfigAttrib(dpy, cfg, attr, value);
    if (attr == EGL_NATIVE_VISUAL_ID && ret && value) {
        EGLint orig = *value;
        EGLint alpha = -1;
        real_eglGetConfigAttrib(dpy, cfg, EGL_ALPHA_SIZE, &alpha);
        EGLint patched = (alpha > 0) ? (EGLint)ARGB8888_FOURCC : (EGLint)XRGB8888_FOURCC;
        if (orig == 0) {
            *value = patched;
            if (nvid_log_count < 80) {
                plog("[NVIDFIX] NATIVE_VISUAL_ID cfg=%p alpha=%d orig=0x0 -> 0x%x\n", (void*)cfg, (int)alpha, (unsigned)*value);
                nvid_log_count++;
            }
        } else {
            if (nvid_log_count < 80) {
                plog("[NVIDFIX] NATIVE_VISUAL_ID cfg=%p alpha=%d orig=0x%x (pass-through)\n", (void*)cfg, (int)alpha, (unsigned)orig);
                nvid_log_count++;
            }
        }
    }
    return ret;
}

EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint *attribs, EGLConfig *cfgs,
                           EGLint config_size, EGLint *num_config) {
    ensure_real();
    if (!real_eglChooseConfig) { if (num_config) *num_config = 0; return EGL_FALSE; }
    plog("[NVIDFIX] eglChooseConfig(dpy=%p config_size=%d)\n", (void*)dpy, (int)config_size);
    if (attribs) {
        for (const EGLint *p = attribs; *p != EGL_NONE; p += 2) {
            plog("[NVIDFIX]   attr 0x%x = 0x%x\n", (unsigned)p[0], (unsigned)p[1]);
            if (p > attribs + 64) { plog("[NVIDFIX]   (trunc)\n"); break; }
        }
    }
    EGLBoolean ret = real_eglChooseConfig(dpy, attribs, cfgs, config_size, num_config);
    plog("[NVIDFIX] eglChooseConfig -> %d ncfg=%d\n", (int)ret, num_config ? (int)*num_config : -1);
    /* read via real function to show original nvid (and also to avoid our patch hiding it) */
    if (ret && cfgs && num_config && *num_config > 0 && real_eglGetConfigAttrib) {
        int show = *num_config < 4 ? *num_config : 4;
        for (int i = 0; i < show; i++) {
            EGLint id=-1, nv=-1, alpha=-1, r=-1,g=-1,b=-1;
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_CONFIG_ID, &id);
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_NATIVE_VISUAL_ID, &nv);
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_ALPHA_SIZE, &alpha);
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_RED_SIZE, &r);
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_GREEN_SIZE, &g);
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_BLUE_SIZE, &b);
            plog("[NVIDFIX]   cfg[%d] id=%d alpha=%d nvid_orig=0x%x RGBA=%d/%d/%d/%d\n", i, id, (int)alpha, (unsigned)nv, r,g,b,(int)alpha);
        }
    }
    return ret;
}

EGLBoolean eglGetConfigs(EGLDisplay dpy, EGLConfig *cfgs, EGLint config_size, EGLint *num_config) {
    ensure_real();
    if (!real_eglGetConfigs) { if (num_config) *num_config = 0; return EGL_FALSE; }
    EGLBoolean ret = real_eglGetConfigs(dpy, cfgs, config_size, num_config);
    plog("[NVIDFIX] eglGetConfigs(config_size=%d) -> %d ncfg=%d\n", (int)config_size, (int)ret, num_config ? (int)*num_config : -1);
    return ret;
}

EGLSurface eglCreateWindowSurface(EGLDisplay dpy, EGLConfig cfg,
                                  EGLNativeWindowType win, const EGLint *attribs) {
    ensure_real();
    if (!real_eglCreateWindowSurface) return (EGLSurface)0;
    EGLint id = -1, nv = -1, alpha = -1;
    if (cfg && real_eglGetConfigAttrib) {
        real_eglGetConfigAttrib(dpy, cfg, EGL_CONFIG_ID, &id);
        real_eglGetConfigAttrib(dpy, cfg, EGL_NATIVE_VISUAL_ID, &nv);
        real_eglGetConfigAttrib(dpy, cfg, EGL_ALPHA_SIZE, &alpha);
    } else {
        plog("[NVIDFIX] eglCreateWindowSurface called with cfg=%p (NULL cfg)\n", (void*)cfg);
    }
    EGLSurface surf = real_eglCreateWindowSurface(dpy, cfg, win, attribs);
    plog("[NVIDFIX] eglCreateWindowSurface(cfg=%p cfg_id=%d alpha=%d nvid_orig=0x%x) -> %p\n",
         (void*)cfg, (int)id, (int)alpha, (unsigned)nv, (void*)surf);
    return surf;
}
