#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <mir_toolkit/mir_client_library.h>

static FILE *g_log;
static void ensure_log(void){
    if (g_log) return;
    const char *p = getenv("MIR_FORMAT_PROBE_LOG");
    if (!p || !*p) p = "/home/phablet/utroot-egl-debug/mir-format-probe-hook.log";
    g_log = fopen(p, "a");
    if (!g_log) g_log = stderr;
}
__attribute__((constructor)) static void init_probe(void){ ensure_log(); fprintf(g_log, "[HOOK] init pid=%d\n", (int)getpid()); fflush(g_log); }

static void plog(const char *fmt, ...) {
    ensure_log();
    va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap);
    fflush(g_log);
    va_list ap2; va_start(ap2, fmt); vfprintf(stderr, fmt, ap2); va_end(ap2);
}

static void *resolve_sym(const char *name, const char *lib_fallback) {
    void *s = dlsym(RTLD_NEXT, name);
    if (s) return s;
    /* fallback for RTLD_LOCAL-loaded libs */
    const char *libs[] = {lib_fallback, "libEGL.so.1", "libEGL.so", "libmirclient.so.9", "libmirclient.so", NULL};
    for (int i=0; libs[i]; i++) {
        if (!libs[i]) continue;
        void *h = dlopen(libs[i], RTLD_LAZY | RTLD_NOLOAD);
        if (!h) h = dlopen(libs[i], RTLD_LAZY);
        if (h) {
            s = dlsym(h, name);
            if (s) return s;
        }
    }
    return NULL;
}

/* mir_connection_get_egl_pixel_format */
/* Mir 1.8.3 actual signature (from header): (MirConnection*, void*, void*) */
typedef MirPixelFormat (*fn_get_egl_pixel_format)(MirConnection*, void*, void*);
static fn_get_egl_pixel_format real_get_egl_pixel_format;
MirPixelFormat mir_connection_get_egl_pixel_format(MirConnection *conn, void *disp, void *cfg) {
    if (!real_get_egl_pixel_format) real_get_egl_pixel_format = (fn_get_egl_pixel_format)resolve_sym("mir_connection_get_egl_pixel_format", "libmirclient.so.9");
    MirPixelFormat ret = mir_pixel_format_invalid;
    if (real_get_egl_pixel_format) ret = real_get_egl_pixel_format(conn, disp, cfg);
    else plog("[HOOK] real mir_connection_get_egl_pixel_format not found\n");
    plog("[HOOK] mir_connection_get_egl_pixel_format(conn=%p, disp=%p, cfg=%p) -> %d (0x%x)\n",
         (void*)conn, disp, cfg, (int)ret, (unsigned)ret);
    return ret;
}

/* mir_surface_spec_set_pixel_format */
typedef void (*fn_set_pixel_format)(MirSurfaceSpec*, MirPixelFormat);
static fn_set_pixel_format real_set_pixel_format;
void mir_surface_spec_set_pixel_format(MirSurfaceSpec *spec, MirPixelFormat fmt) {
    if (!real_set_pixel_format) real_set_pixel_format = (fn_set_pixel_format)resolve_sym("mir_surface_spec_set_pixel_format", "libmirclient.so.9");
    plog("[HOOK] mir_surface_spec_set_pixel_format(spec=%p, fmt=%d 0x%x)\n", (void*)spec, (int)fmt, (unsigned)fmt);
    if (real_set_pixel_format) real_set_pixel_format(spec, fmt);
    else plog("[HOOK] real mir_surface_spec_set_pixel_format not found\n");
}

/* mir_connection_get_available_surface_formats */
typedef void (*fn_get_formats)(MirConnection*, MirPixelFormat*, unsigned int, unsigned int*);
static fn_get_formats real_get_formats;
void mir_connection_get_available_surface_formats(MirConnection *conn, MirPixelFormat *formats, unsigned int formats_size, unsigned int *num_valid_formats) {
    if (!real_get_formats) real_get_formats = (fn_get_formats)resolve_sym("mir_connection_get_available_surface_formats", "libmirclient.so.9");
    if (!real_get_formats) { plog("[HOOK] real mir_connection_get_available_surface_formats not found\n"); if (num_valid_formats) *num_valid_formats=0; return; }
    real_get_formats(conn, formats, formats_size, num_valid_formats);
    unsigned int n = num_valid_formats ? *num_valid_formats : 0;
    plog("[HOOK] mir_connection_get_available_surface_formats() -> n=%u\n", n);
    for (unsigned int i=0; i<n && i<formats_size; i++) plog("[HOOK]   format[%u]=%d (0x%x)\n", i, (int)formats[i], (unsigned)formats[i]);
}

/* eglChooseConfig */
typedef EGLBoolean (*fn_choose)(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*);
static fn_choose real_choose;
EGLBoolean eglChooseConfig(EGLDisplay dpy, const EGLint *attribs, EGLConfig *configs, EGLint config_size, EGLint *num_config) {
    if (!real_choose) real_choose = (fn_choose)resolve_sym("eglChooseConfig", "libEGL.so.1");
    plog("[HOOK] eglChooseConfig(dpy=%p config_size=%d)\n", (void*)dpy, (int)config_size);
    if (attribs) {
        for (const EGLint *p = attribs; *p != EGL_NONE; p += 2) {
            plog("[HOOK]   attrib 0x%x (%d) = 0x%x (%d)\n", (unsigned)p[0], (int)p[0], (unsigned)p[1], (int)p[1]);
            if (p > attribs + 64) { plog("[HOOK]   (attrib list too long, trunc)\n"); break; }
        }
    }
    if (!real_choose) { plog("[HOOK] real eglChooseConfig not found\n"); if (num_config) *num_config=0; return EGL_FALSE; }
    EGLBoolean ret = real_choose(dpy, attribs, configs, config_size, num_config);
    plog("[HOOK] eglChooseConfig -> %d num_config=%d\n", (int)ret, num_config ? (int)*num_config : -1);
    /* dump chosen config attrs */
    if (ret && num_config && *num_config > 0 && configs && configs[0]) {
        EGLConfig c = configs[0];
        EGLint v=0;
        static EGLBoolean (*real_getcfg)(EGLDisplay,EGLConfig,EGLint,EGLint*);
        if (!real_getcfg) real_getcfg = (EGLBoolean (*)(EGLDisplay,EGLConfig,EGLint,EGLint*))resolve_sym("eglGetConfigAttrib", "libEGL.so.1");
        if (real_getcfg) {
            EGLint keys[] = {EGL_RED_SIZE,EGL_GREEN_SIZE,EGL_BLUE_SIZE,EGL_ALPHA_SIZE,EGL_DEPTH_SIZE,EGL_STENCIL_SIZE,EGL_NATIVE_VISUAL_ID,EGL_SURFACE_TYPE,EGL_RENDERABLE_TYPE,EGL_CONFIG_ID,0x3027 /*EGL_CONFIG_CAVEAT*/};
            const char* names[] = {"RED","GREEN","BLUE","ALPHA","DEPTH","STENCIL","NATIVE_VISUAL_ID","SURFACE_TYPE","RENDERABLE_TYPE","CONFIG_ID","CAVEAT"};
            for (int i=0; keys[i]; i++) { if (real_getcfg(dpy,c,keys[i],&v)) plog("[HOOK]   chosen.%s=%d (0x%x)\n", names[i], (int)v, (unsigned)v); }
        }
    }
    return ret;
}
