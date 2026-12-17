#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

typedef void *EGLDisplay;
typedef void *EGLConfig;
typedef void *EGLContext;
typedef void *EGLSurface;
typedef void *EGLNativeDisplayType;
typedef void (*__eglMustCastToProperFunctionPointerType)(void);
typedef int32_t EGLint;
typedef unsigned int EGLBoolean;
typedef unsigned int EGLenum;
#define EGL_FALSE 0
#define EGL_TRUE  1
#define EGL_NONE  0x3038

static void elog(const char *fmt, ...) {
    const char *paths[] = {"/home/phablet/egl-hook.log", "/run/phablet/egl-hook.log", "/tmp/egl-hook.log", NULL};
    for (int i = 0; paths[i]; i++) {
        FILE *f = fopen(paths[i], "a");
        if (!f) continue;
        va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
        fprintf(f, "\n"); fclose(f); return;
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
        default: return "EGL_OTHER";
    }
}

typedef EGLDisplay (*PFN_eglGetDisplay)(EGLNativeDisplayType);
typedef EGLDisplay (*PFN_eglGetPlatformDisplay)(EGLenum, void*, const EGLint*);
typedef EGLBoolean (*PFN_eglInitialize)(EGLDisplay, EGLint*, EGLint*);
typedef EGLBoolean (*PFN_eglBindAPI)(EGLenum);
typedef const char* (*PFN_eglQueryString)(EGLDisplay, EGLint);
typedef EGLBoolean (*PFN_eglGetConfigs)(EGLDisplay, EGLConfig*, EGLint, EGLint*);
typedef EGLBoolean (*PFN_eglChooseConfig)(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*);
typedef EGLBoolean (*PFN_eglGetConfigAttrib)(EGLDisplay, EGLConfig, EGLint, EGLint*);
typedef EGLint (*PFN_eglGetError)(void);
typedef __eglMustCastToProperFunctionPointerType (*PFN_eglGetProcAddress)(const char *);

static PFN_eglGetDisplay real_eglGetDisplay;
static PFN_eglGetPlatformDisplay real_eglGetPlatformDisplay;
static PFN_eglInitialize real_eglInitialize;
static PFN_eglBindAPI real_eglBindAPI;
static PFN_eglQueryString real_eglQueryString;
static PFN_eglGetConfigs real_eglGetConfigs;
static PFN_eglChooseConfig real_eglChooseConfig;
static PFN_eglGetConfigAttrib real_eglGetConfigAttrib;
static PFN_eglGetError real_eglGetError;
static PFN_eglGetProcAddress real_eglGetProcAddress;

static void *sym(const char *name) {
    void *p = dlsym(RTLD_NEXT, name);
    if (!p) p = dlsym(RTLD_DEFAULT, name);
    return p;
}
static void resolve_real(void) {
    if (!real_eglGetDisplay) real_eglGetDisplay = (PFN_eglGetDisplay)sym("eglGetDisplay");
    if (!real_eglGetPlatformDisplay) real_eglGetPlatformDisplay = (PFN_eglGetPlatformDisplay)sym("eglGetPlatformDisplay");
    if (!real_eglInitialize) real_eglInitialize = (PFN_eglInitialize)sym("eglInitialize");
    if (!real_eglBindAPI) real_eglBindAPI = (PFN_eglBindAPI)sym("eglBindAPI");
    if (!real_eglQueryString) real_eglQueryString = (PFN_eglQueryString)sym("eglQueryString");
    if (!real_eglGetConfigs) real_eglGetConfigs = (PFN_eglGetConfigs)sym("eglGetConfigs");
    if (!real_eglChooseConfig) real_eglChooseConfig = (PFN_eglChooseConfig)sym("eglChooseConfig");
    if (!real_eglGetConfigAttrib) real_eglGetConfigAttrib = (PFN_eglGetConfigAttrib)sym("eglGetConfigAttrib");
    if (!real_eglGetError) real_eglGetError = (PFN_eglGetError)sym("eglGetError");
    if (!real_eglGetProcAddress) real_eglGetProcAddress = (PFN_eglGetProcAddress)sym("eglGetProcAddress");
}

__attribute__((constructor))
static void hook_init(void) {
    resolve_real();
    elog("=== egl_hook v3 loaded pid=%d ===", (int)getpid());
    const char *e = getenv("EGL_PLATFORM");
    elog("  EGL_PLATFORM=%s", e ? e : "(unset)");
    e = getenv("WAYLAND_DISPLAY"); elog("  WAYLAND_DISPLAY=%s", e ? e : "(unset)");
    e = getenv("MIR_SOCKET"); elog("  MIR_SOCKET=%s", e ? e : "(unset)");
    e = getenv("QT_QPA_PLATFORM"); elog("  QT_QPA_PLATFORM=%s", e ? e : "(unset)");
    /* EGL_NO_DISPLAY query (EGL 1.5) */
    if (real_eglQueryString) {
        const char *ext = real_eglQueryString((EGLDisplay)0, 0x3055); /* EGL_EXTENSIONS */
        EGLint err = real_eglGetError ? real_eglGetError() : -1;
        elog("  EGL_NO_DISPLAY extensions err=0x%x(%s): %s", (unsigned)err, egl_err_str(err), ext ? ext : "(null)");
    } else {
        elog("  eglQueryString not resolved at init");
    }
    elog("  real_eglGetError=%p real_eglGetPlatformDisplay=%p", (void*)real_eglGetError, (void*)real_eglGetPlatformDisplay);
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
        else if (k == 0x3038) name = " EGL_CONFORMANT";
        else if (k == 0x3027) name = " EGL_CONFIG_CAVEAT";
        elog("  attr 0x%x=%d%s", (unsigned)k, (int)v, name);
    }
}

EGLDisplay eglGetDisplay(EGLNativeDisplayType native) {
    resolve_real();
    EGLDisplay d = real_eglGetDisplay ? real_eglGetDisplay(native) : (EGLDisplay)0;
    EGLint err = real_eglGetError ? real_eglGetError() : -1;
    elog("=== eglGetDisplay pid=%d native=%p -> display=%p err=0x%x(%s) ===", (int)getpid(), native, d, (unsigned)err, egl_err_str(err));
    return d;
}

EGLDisplay eglGetPlatformDisplay(EGLenum platform, void *native, const EGLint *attrib_list) {
    resolve_real();
    EGLDisplay d = (EGLDisplay)0;
    if (real_eglGetPlatformDisplay) d = real_eglGetPlatformDisplay(platform, native, attrib_list);
    else if (real_eglGetProcAddress) {
        PFN_eglGetPlatformDisplay p = (PFN_eglGetPlatformDisplay)real_eglGetProcAddress("eglGetPlatformDisplay");
        if (p) d = p(platform, native, attrib_list);
    }
    EGLint err = real_eglGetError ? real_eglGetError() : -1;
    elog("=== eglGetPlatformDisplay pid=%d platform=0x%x native=%p -> display=%p err=0x%x(%s) ===", (int)getpid(), (unsigned)platform, native, d, (unsigned)err, egl_err_str(err));
    return d;
}

EGLBoolean eglInitialize(EGLDisplay dpy, EGLint *major, EGLint *minor) {
    resolve_real();
    EGLint maj=0,min=0;
    EGLBoolean ret = real_eglInitialize ? real_eglInitialize(dpy, &maj, &min) : EGL_FALSE;
    EGLint err = real_eglGetError ? real_eglGetError() : -1;
    elog("=== eglInitialize pid=%d dpy=%p -> ret=%d major=%d minor=%d err=0x%x(%s) ===", (int)getpid(), dpy, (int)ret, (int)maj, (int)min, (unsigned)err, egl_err_str(err));
    if (major) *major = maj;
    if (minor) *minor = min;
    if (ret && real_eglQueryString) {
        const char *v = real_eglQueryString(dpy, 0x3053); /* EGL_VENDOR */
        const char *ver = real_eglQueryString(dpy, 0x3054); /* EGL_VERSION */
        const char *ce = real_eglQueryString(dpy, 0x308D); /* EGL_CLIENT_APIS */
        const char *ext = real_eglQueryString(dpy, 0x3055); /* EGL_EXTENSIONS */
        elog("  vendor=%s", v ? v : "(null)");
        elog("  version=%s", ver ? ver : "(null)");
        elog("  client_apis=%s", ce ? ce : "(null)");
        elog("  extensions=%s", ext ? ext : "(null)");
    }
    if (ret && real_eglGetConfigs) {
        EGLint count = -1;
        EGLBoolean rc = real_eglGetConfigs(dpy, NULL, 0, &count);
        EGLint err2 = real_eglGetError ? real_eglGetError() : -1;
        elog("  eglGetConfigs count ret=%d count=%d err=0x%x(%s)", (int)rc, (int)count, (unsigned)err2, egl_err_str(err2));
    }
    return ret;
}

EGLBoolean eglBindAPI(EGLenum api) {
    resolve_real();
    EGLBoolean ret = real_eglBindAPI ? real_eglBindAPI(api) : EGL_FALSE;
    EGLint err = real_eglGetError ? real_eglGetError() : -1;
    elog("=== eglBindAPI pid=%d api=0x%x -> ret=%d err=0x%x(%s) ===", (int)getpid(), (unsigned)api, (int)ret, (unsigned)err, egl_err_str(err));
    return ret;
}

EGLBoolean eglGetConfigs(EGLDisplay dpy, EGLConfig *configs, EGLint config_size, EGLint *num_config) {
    resolve_real();
    EGLBoolean ret = real_eglGetConfigs ? real_eglGetConfigs(dpy, configs, config_size, num_config) : EGL_FALSE;
    EGLint err = real_eglGetError ? real_eglGetError() : -1;
    elog("=== eglGetConfigs pid=%d dpy=%p cfg_size=%d -> ret=%d num_config=%d err=0x%x(%s) ===", (int)getpid(), dpy, (int)config_size, (int)ret, (num_config?(int)*num_config:-1), (unsigned)err, egl_err_str(err));
    return ret;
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
    if (!procname) return (__eglMustCastToProperFunctionPointerType)0;
    if (strcmp(procname, "eglChooseConfig") == 0) { elog("=== eglGetProcAddress asked for eglChooseConfig pid=%d ===", (int)getpid()); return (__eglMustCastToProperFunctionPointerType)eglChooseConfig; }
    if (strcmp(procname, "eglGetDisplay") == 0) return (__eglMustCastToProperFunctionPointerType)eglGetDisplay;
    if (strcmp(procname, "eglGetPlatformDisplay") == 0) return (__eglMustCastToProperFunctionPointerType)eglGetPlatformDisplay;
    if (strcmp(procname, "eglInitialize") == 0) return (__eglMustCastToProperFunctionPointerType)eglInitialize;
    if (strcmp(procname, "eglBindAPI") == 0) return (__eglMustCastToProperFunctionPointerType)eglBindAPI;
    if (strcmp(procname, "eglGetConfigs") == 0) return (__eglMustCastToProperFunctionPointerType)eglGetConfigs;
    if (strcmp(procname, "eglGetPlatformDisplayEXT") == 0) return (__eglMustCastToProperFunctionPointerType)eglGetPlatformDisplay;
    if (real_eglGetProcAddress) return real_eglGetProcAddress(procname);
    return (__eglMustCastToProperFunctionPointerType)dlsym(RTLD_NEXT, procname);
}
