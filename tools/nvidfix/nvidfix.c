#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <EGL/egl.h>

#define ARGB8888_FOURCC 0x34325241u
#define XRGB8888_FOURCC 0x34325258u

static FILE *g_log;
static void ensure_log(void){
    if (g_log) return;
    const char *p = getenv("NVIDFIX_LOG");
    if (!p || !*p) p = "/home/phablet/utroot-egl-debug/nvidfix-hook.log";
    g_log = fopen(p, "a");
    if (!g_log) g_log = stderr;
}
__attribute__((constructor)) static void init_nvidfix(void){ ensure_log(); fprintf(g_log, "[NVIDFIX] init pid=%d\n", (int)getpid()); fflush(g_log); }

static void plog(const char *fmt, ...) {
    ensure_log();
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

static EGLBoolean (*real_eglGetConfigAttrib)(EGLDisplay, EGLConfig, EGLint, EGLint*) = NULL;
static EGLBoolean (*real_eglChooseConfig)(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*) = NULL;
static EGLBoolean (*real_eglGetConfigs)(EGLDisplay, EGLConfig*, EGLint, EGLint*) = NULL;

static void ensure_real(void) {
    if (!real_eglGetConfigAttrib) real_eglGetConfigAttrib = (EGLBoolean (*)(EGLDisplay,EGLConfig,EGLint,EGLint*))resolve_sym("eglGetConfigAttrib", "libEGL.so.1");
    if (!real_eglChooseConfig) real_eglChooseConfig = (EGLBoolean (*)(EGLDisplay,const EGLint*,EGLConfig*,EGLint,EGLint*))resolve_sym("eglChooseConfig", "libEGL.so.1");
    if (!real_eglGetConfigs) real_eglGetConfigs = (EGLBoolean (*)(EGLDisplay,EGLConfig*,EGLint,EGLint*))resolve_sym("eglGetConfigs", "libEGL.so.1");
}

EGLBoolean eglGetConfigAttrib(EGLDisplay dpy, EGLConfig cfg, EGLint attr, EGLint *value) {
    ensure_real();
    if (!real_eglGetConfigAttrib) { if (value) *value = 0; return EGL_FALSE; }
    EGLBoolean ret = real_eglGetConfigAttrib(dpy, cfg, attr, value);
    if (attr == EGL_NATIVE_VISUAL_ID && value) {
        EGLint orig = *value;
        if (orig == 0) {
            /* choose fourcc based on alpha size if possible */
            EGLint alpha = -1;
            if (real_eglGetConfigAttrib(dpy, cfg, EGL_ALPHA_SIZE, &alpha) && alpha == 0)
                *value = (EGLint)XRGB8888_FOURCC;
            else
                *value = (EGLint)ARGB8888_FOURCC;
            plog("[NVIDFIX] eglGetConfigAttrib(dpy=%p cfg=%p NATIVE_VISUAL_ID) orig=0x0 alpha=%d -> patched=0x%x\n",
                 (void*)dpy, (void*)cfg, (int)alpha, (unsigned)*value);
        } else {
            plog("[NVIDFIX] eglGetConfigAttrib(dpy=%p cfg=%p NATIVE_VISUAL_ID) orig=0x%x (pass-through)\n",
                 (void*)dpy, (void*)cfg, (unsigned)orig);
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
            plog("[NVIDFIX]   attrib 0x%x (%d) = 0x%x (%d)\n", (unsigned)p[0], (int)p[0], (unsigned)p[1], (int)p[1]);
            if (p > attribs + 64) { plog("[NVIDFIX]   (trunc)\n"); break; }
        }
    }
    EGLBoolean ret = real_eglChooseConfig(dpy, attribs, cfgs, config_size, num_config);
    plog("[NVIDFIX] eglChooseConfig -> %d ncfg=%d\n", (int)ret, num_config ? (int)*num_config : -1);
    if (ret && cfgs && num_config && *num_config > 0 && real_eglGetConfigAttrib) {
        int show = *num_config < 4 ? *num_config : 4;
        for (int i = 0; i < show; i++) {
            EGLint id=-1, nv=-1, a=-1, r=-1,g=-1,b=-1;
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_CONFIG_ID, &id);
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_NATIVE_VISUAL_ID, &nv);
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_ALPHA_SIZE, &a);
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_RED_SIZE, &r);
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_GREEN_SIZE, &g);
            real_eglGetConfigAttrib(dpy, cfgs[i], EGL_BLUE_SIZE, &b);
            plog("[NVIDFIX]   cfg[%d] id=%d nvid(orig)=0x%x RGBA=%d/%d/%d/%d\n", i, id, (unsigned)nv, r,g,b,a);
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
