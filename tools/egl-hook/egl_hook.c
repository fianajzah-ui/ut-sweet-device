#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>

typedef void *EGLDisplay;
typedef void *EGLConfig;
typedef void *EGLContext;
typedef void *EGLSurface;
typedef void (*__eglMustCastToProperFunctionPointerType)(void);
typedef int32_t EGLint;
typedef unsigned int EGLBoolean;
#define EGL_FALSE 0
#define EGL_TRUE  1
#define EGL_NONE  0x3038

static void elog(const char *fmt, ...) {
    const char *paths[] = {"/home/phablet/egl-hook.log", "/run/phablet/egl-hook.log", "/tmp/egl-hook.log", NULL};
    for (int i = 0; paths[i]; i++) {
        FILE *f = fopen(paths[i], "a");
        if (!f) continue;
        va_list ap;
        va_start(ap, fmt);
        vfprintf(f, fmt, ap);
        va_end(ap);
        fprintf(f, "\n");
        fclose(f);
        return;
    }
}

static const char *egl_err_str(EGLint e) {
    switch (e) {
        case 0x3000: return "EGL_SUCCESS";
        case 0x3001: return "EGL_NOT_INITIALIZED";
        case 0x3002: return "EGL_BAD_ACCESS";
        case 0x3003: return "EGL_BAD_ALLOC";
        case 0x3004: return "EGL_BAD_ATTRIBUTE";
        case 0x3005: return "EGL_BAD_CONFIG";
        case 0x3006: return "EGL_BAD_CONTEXT";
        case 0x3007: return "EGL_BAD_CURRENT_SURFACE";
        case 0x3008: return "EGL_BAD_DISPLAY";
        case 0x3009: return "EGL_BAD_MATCH";
        case 0x300A: return "EGL_BAD_NATIVE_PIXMAP";
        case 0x300B: return "EGL_BAD_NATIVE_WINDOW";
        case 0x300C: return "EGL_BAD_PARAMETER";
        case 0x300D: return "EGL_BAD_SURFACE";
        default: return "EGL_UNKNOWN";
    }
}

typedef EGLBoolean (*PFN_eglChooseConfig)(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*);
typedef EGLBoolean (*PFN_eglGetConfigAttrib)(EGLDisplay, EGLConfig, EGLint, EGLint*);
typedef EGLint (*PFN_eglGetError)(void);
typedef __eglMustCastToProperFunctionPointerType (*PFN_eglGetProcAddress)(const char *);

static PFN_eglChooseConfig real_eglChooseConfig;
static PFN_eglGetConfigAttrib real_eglGetConfigAttrib;
static PFN_eglGetError real_eglGetError;
static PFN_eglGetProcAddress real_eglGetProcAddress;

__attribute__((constructor))
static void hook_init(void) {
    elog("=== egl_hook v2 loaded pid=%d ===", (int)getpid());
}

static void dump_attribs(const EGLint *attrib_list) {
    if (!attrib_list) { elog("  attrib_list=(null)"); return; }
    for (int i = 0; i < 64; i += 2) {
        EGLint k = attrib_list[i];
        if (k == EGL_NONE) { elog("  attr EGL_NONE"); break; }
        EGLint v = attrib_list[i+1];
        const char *name = "";
        if (k == 0x3028) name = " EGL_CONFIG_ID";
        else if (k == 0x3033) name = " EGL_SURFACE_TYPE";
        else if (k == 0x3024) name = " EGL_RED_SIZE";
        else if (k == 0x3023) name = " EGL_GREEN_SIZE";
        else if (k == 0x3022) name = " EGL_BLUE_SIZE";
        else if (k == 0x3021) name = " EGL_ALPHA_SIZE";
        else if (k == 0x3025) name = " EGL_DEPTH_SIZE";
        else if (k == 0x3026) name = " EGL_STENCIL_SIZE";
        else if (k == 0x3040) name = " EGL_RENDERABLE_TYPE";
        else if (k == 0x3032) name = " EGL_BUFFER_SIZE";
        else if (k == 0x3031) name = " EGL_SAMPLES";
        else if (k == 0x3037) name = " EGL_NATIVE_VISUAL_TYPE";
        else if (k == 0x3027) name = " EGL_CONFIG_CAVEAT";
        else if (k == 0x302C) name = " EGL_MAX_PBUFFER_WIDTH";
        elog("  attr 0x%x=%d%s", (unsigned)k, (int)v, name);
    }
}

static void resolve_real(void) {
    if (!real_eglChooseConfig) real_eglChooseConfig = (PFN_eglChooseConfig)dlsym(RTLD_NEXT, "eglChooseConfig");
    if (!real_eglGetConfigAttrib) real_eglGetConfigAttrib = (PFN_eglGetConfigAttrib)dlsym(RTLD_NEXT, "eglGetConfigAttrib");
    if (!real_eglGetError) real_eglGetError = (PFN_eglGetError)dlsym(RTLD_NEXT, "eglGetError");
    if (!real_eglGetProcAddress) real_eglGetProcAddress = (PFN_eglGetProcAddress)dlsym(RTLD_NEXT, "eglGetProcAddress");
}

EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint *attrib_list,
                           EGLConfig *configs, EGLint config_size, EGLint *num_config) {
    resolve_real();
    elog("=== eglChooseConfig pid=%d dpy=%p cfg_size=%d ===", (int)getpid(), dpy, (int)config_size);
    dump_attribs(attrib_list);
    EGLBoolean ret = real_eglChooseConfig ? real_eglChooseConfig(dpy, attrib_list, configs, config_size, num_config) : EGL_FALSE;
    EGLint err = real_eglGetError ? real_eglGetError() : -1;
    elog("  -> ret=%d num_config=%d err=0x%x(%s)", (int)ret, (num_config ? (int)*num_config : -1), (unsigned)err, egl_err_str(err));
    if (ret && num_config && *num_config > 0 && configs && real_eglGetConfigAttrib) {
        EGLint n = *num_config; if (n > 8) n = 8;
        for (EGLint i = 0; i < n; i++) {
            EGLint id=-1,r=-1,g=-1,b=-1,a=-1,depth=-1,stencil=-1,surf=-1,render=-1;
            real_eglGetConfigAttrib(dpy, configs[i], 0x3028, &id);
            real_eglGetConfigAttrib(dpy, configs[i], 0x3024, &r);
            real_eglGetConfigAttrib(dpy, configs[i], 0x3023, &g);
            real_eglGetConfigAttrib(dpy, configs[i], 0x3022, &b);
            real_eglGetConfigAttrib(dpy, configs[i], 0x3021, &a);
            real_eglGetConfigAttrib(dpy, configs[i], 0x3025, &depth);
            real_eglGetConfigAttrib(dpy, configs[i], 0x3026, &stencil);
            real_eglGetConfigAttrib(dpy, configs[i], 0x3033, &surf);
            real_eglGetConfigAttrib(dpy, configs[i], 0x3040, &render);
            elog("  cfg[%d] id=0x%x rgba=%d/%d/%d/%d depth=%d stencil=%d surface=0x%x render=0x%x",
                 (int)i, (unsigned)id, r,g,b,a, depth, stencil, (unsigned)surf, (unsigned)render);
        }
    } else if (ret && num_config && *num_config == 0) {
        elog("  (no configs matched)");
    }
    return ret;
}

__eglMustCastToProperFunctionPointerType eglGetProcAddress(const char *procname) {
    resolve_real();
    if (procname && strcmp(procname, "eglChooseConfig") == 0) {
        elog("=== eglGetProcAddress asked for eglChooseConfig pid=%d ===", (int)getpid());
        return (__eglMustCastToProperFunctionPointerType)eglChooseConfig;
    }
    if (real_eglGetProcAddress) return real_eglGetProcAddress(procname);
    return (__eglMustCastToProperFunctionPointerType)dlsym(RTLD_NEXT, procname);
}
