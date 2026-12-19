#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>

#ifndef EGL_OPENGL_ES3_BIT
#define EGL_OPENGL_ES3_BIT 0x00000040
#endif

static const char *surface_type_str(EGLint v, char *buf, size_t n) {
    buf[0] = 0;
    if (v & EGL_WINDOW_BIT)  strncat(buf, "WINDOW|", n - strlen(buf) - 1);
    if (v & EGL_PBUFFER_BIT) strncat(buf, "PBUFFER|", n - strlen(buf) - 1);
    if (v & EGL_PIXMAP_BIT)  strncat(buf, "PIXMAP|", n - strlen(buf) - 1);
    if (buf[0] == 0) { snprintf(buf, n, "0x%x", (unsigned)v); return buf; }
    if (buf[strlen(buf)-1] == '|') buf[strlen(buf)-1] = 0;
    return buf;
}

static const char *renderable_str(EGLint v, char *buf, size_t n) {
    buf[0] = 0;
    if (v & EGL_OPENGL_ES_BIT)   strncat(buf, "ES1|", n - strlen(buf) - 1);
    if (v & EGL_OPENGL_ES2_BIT)  strncat(buf, "ES2|", n - strlen(buf) - 1);
    if (v & EGL_OPENGL_ES3_BIT)  strncat(buf, "ES3|", n - strlen(buf) - 1);
#ifdef EGL_OPENGL_BIT
    if (v & EGL_OPENGL_BIT)      strncat(buf, "GL|",  n - strlen(buf) - 1);
#endif
    if (buf[0] == 0) { snprintf(buf, n, "0x%x", (unsigned)v); return buf; }
    if (buf[strlen(buf)-1] == '|') buf[strlen(buf)-1] = 0;
    return buf;
}

static void dump_for_display(EGLDisplay dpy, const char *name) {
    EGLint maj=0, min=0;
    if (!eglInitialize(dpy, &maj, &min)) {
        fprintf(stderr, "[ENUM] eglInitialize failed for %s: 0x%x\n", name, (unsigned)eglGetError());
        return;
    }
    fprintf(stderr, "[ENUM] === display %s ===\n", name);
    fprintf(stderr, "[ENUM] EGL %d.%d\n", maj, min);
    fprintf(stderr, "[ENUM] vendor: %s\n", eglQueryString(dpy, EGL_VENDOR));
    fprintf(stderr, "[ENUM] version: %s\n", eglQueryString(dpy, EGL_VERSION));
    fprintf(stderr, "[ENUM] client_apis: %s\n", eglQueryString(dpy, EGL_CLIENT_APIS));
    fprintf(stderr, "[ENUM] extensions: %s\n", eglQueryString(dpy, EGL_EXTENSIONS));

    EGLint ncfg = 0;
    if (!eglGetConfigs(dpy, NULL, 0, &ncfg)) {
        fprintf(stderr, "[ENUM] eglGetConfigs(count) failed: 0x%x\n", (unsigned)eglGetError());
        return;
    }
    fprintf(stderr, "[ENUM] total configs: %d\n", ncfg);
    EGLConfig *cfgs = (EGLConfig*)calloc((size_t)ncfg > 0 ? (size_t)ncfg : 1, sizeof(EGLConfig));
    if (!cfgs) { fprintf(stderr, "[ENUM] calloc failed\n"); return; }
    if (!eglGetConfigs(dpy, cfgs, ncfg, &ncfg)) {
        fprintf(stderr, "[ENUM] eglGetConfigs(list) failed: 0x%x\n", (unsigned)eglGetError());
        free(cfgs); return;
    }

    for (int i = 0; i < ncfg; i++) {
        EGLint id=0,r=0,g=0,b=0,a=0,depth=0,st=0,surf=0,rend=0,nv=0,nvt=0,cav=0,conf=0,samp=0,sb=0;
        eglGetConfigAttrib(dpy, cfgs[i], EGL_CONFIG_ID, &id);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_RED_SIZE, &r);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_GREEN_SIZE, &g);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_BLUE_SIZE, &b);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_ALPHA_SIZE, &a);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_DEPTH_SIZE, &depth);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_STENCIL_SIZE, &st);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_SURFACE_TYPE, &surf);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_RENDERABLE_TYPE, &rend);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_NATIVE_VISUAL_ID, &nv);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_NATIVE_VISUAL_TYPE, &nvt);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_CONFIG_CAVEAT, &cav);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_CONFORMANT, &conf);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_SAMPLES, &samp);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_SAMPLE_BUFFERS, &sb);
        char sbuf[64], rbuf[64];
        fprintf(stderr,
            "[ENUM] cfg id=%d RGBA=%d/%d/%d/%d DEPTH=%d STENCIL=%d surf=%s(0x%x) rend=%s(0x%x) nvid=0x%x nvtype=0x%x caveat=0x%x conform=0x%x samples=%d sb=%d\n",
            id, r,g,b,a, depth,st,
            surface_type_str(surf,sbuf,sizeof sbuf), (unsigned)surf,
            renderable_str(rend,rbuf,sizeof rbuf), (unsigned)rend,
            (unsigned)nv, (unsigned)nvt, (unsigned)cav, (unsigned)conf, samp, sb);
    }

    fprintf(stderr, "[ENUM] --- configs with NATIVE_VISUAL_ID != 0 ---\n");
    int found = 0;
    for (int i = 0; i < ncfg; i++) {
        EGLint nv=0, id=0;
        eglGetConfigAttrib(dpy, cfgs[i], EGL_NATIVE_VISUAL_ID, &nv);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_CONFIG_ID, &id);
        if (nv != 0) { fprintf(stderr, "[ENUM]   id=%d nvid=0x%x\n", id, (unsigned)nv); found++; }
    }
    if (found == 0) fprintf(stderr, "[ENUM]   (none — all configs have NATIVE_VISUAL_ID=0)\n");
    else fprintf(stderr, "[ENUM]   total with non-zero nvid: %d\n", found);

    fprintf(stderr, "[ENUM] --- WINDOW+ES2 configs with ALPHA=0 ---\n");
    for (int i=0;i<ncfg;i++){
        EGLint nv=0,id=0,a=0,surf=0,rend=0;
        eglGetConfigAttrib(dpy, cfgs[i], EGL_CONFIG_ID, &id);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_ALPHA_SIZE, &a);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_SURFACE_TYPE, &surf);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_RENDERABLE_TYPE, &rend);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_NATIVE_VISUAL_ID, &nv);
        if ((surf & EGL_WINDOW_BIT) && (rend & EGL_OPENGL_ES2_BIT) && a == 0) {
            fprintf(stderr, "[ENUM]   id=%d alpha=%d nvid=0x%x surf=0x%x rend=0x%x\n", id,a,(unsigned)nv,(unsigned)surf,(unsigned)rend);
        }
    }
    fprintf(stderr, "[ENUM] --- WINDOW+ES2 configs with ALPHA=8 ---\n");
    for (int i=0;i<ncfg;i++){
        EGLint nv=0,id=0,a=0,surf=0,rend=0;
        eglGetConfigAttrib(dpy, cfgs[i], EGL_CONFIG_ID, &id);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_ALPHA_SIZE, &a);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_SURFACE_TYPE, &surf);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_RENDERABLE_TYPE, &rend);
        eglGetConfigAttrib(dpy, cfgs[i], EGL_NATIVE_VISUAL_ID, &nv);
        if ((surf & EGL_WINDOW_BIT) && (rend & EGL_OPENGL_ES2_BIT) && a == 8) {
            fprintf(stderr, "[ENUM]   id=%d alpha=%d nvid=0x%x surf=0x%x rend=0x%x\n", id,a,(unsigned)nv,(unsigned)surf,(unsigned)rend);
        }
    }

    free(cfgs);
}

int main(void) {
    EGLDisplay dpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (dpy == EGL_NO_DISPLAY) {
        fprintf(stderr, "[ENUM] eglGetDisplay(DEFAULT) failed: 0x%x\n", (unsigned)eglGetError());
        return 1;
    }
    dump_for_display(dpy, "DEFAULT");
    return 0;
}
