#define _GNU_SOURCE
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <wayland-client.h>
#include <wayland-egl.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <syscall.h>
#include <time.h>

#include "xdg-shell-client-protocol.h"

static struct wl_display *display;
static struct wl_registry *registry;
static struct wl_compositor *compositor;
static struct xdg_wm_base *xdg_wm_base;
static struct wl_surface *surface;
static struct xdg_surface *xdg_surface;
static struct xdg_toplevel *xdg_toplevel;
static struct wl_egl_window *egl_window;
static volatile int configured = 0;

static void xdg_wm_base_ping(void *data, struct xdg_wm_base *wm, uint32_t serial) {
    (void)data; xdg_wm_base_pong(wm, serial);
}
static const struct xdg_wm_base_listener xdg_wm_base_listener = { .ping = xdg_wm_base_ping };

static void xdg_surface_configure(void *data, struct xdg_surface *xs, uint32_t serial) {
    (void)data; xdg_surface_ack_configure(xs, serial); configured = 1;
}
static const struct xdg_surface_listener xdg_surface_listener = { .configure = xdg_surface_configure };

static void xdg_toplevel_configure(void *d, struct xdg_toplevel *t, int32_t w, int32_t h, struct wl_array *s){(void)d;(void)t;(void)w;(void)h;(void)s;}
static void xdg_toplevel_close(void *d, struct xdg_toplevel *t){(void)d;(void)t;}
static const struct xdg_toplevel_listener xdg_toplevel_listener = { .configure = xdg_toplevel_configure, .close = xdg_toplevel_close };

static void registry_global(void *data, struct wl_registry *reg, uint32_t name, const char *interface, uint32_t version) {
    (void)data;
    fprintf(stderr, "[WPROBE] global: %s v%u\n", interface, version);
    if (strcmp(interface, wl_compositor_interface.name) == 0) {
        compositor = wl_registry_bind(reg, name, &wl_compositor_interface, 4);
    } else if (strcmp(interface, xdg_wm_base_interface.name) == 0) {
        xdg_wm_base = wl_registry_bind(reg, name, &xdg_wm_base_interface, 1);
        xdg_wm_base_add_listener(xdg_wm_base, &xdg_wm_base_listener, NULL);
    }
}
static void registry_global_remove(void *d, struct wl_registry *r, uint32_t n){(void)d;(void)r;(void)n;}
static const struct wl_registry_listener registry_listener = { .global = registry_global, .global_remove = registry_global_remove };

int main(int argc, char **argv) {
    float cr=0, cg=1, cb=1, ca=1; /* cyan default */
    int frames=180, w=400, h=400;
    if (argc>1) cr=atof(argv[1]);
    if (argc>2) cg=atof(argv[2]);
    if (argc>3) cb=atof(argv[3]);
    if (argc>4) ca=atof(argv[4]);
    if (argc>5) frames=atoi(argv[5]);
    if (argc>6) w=atoi(argv[6]);
    if (argc>7) h=atoi(argv[7]);
    fprintf(stderr, "[WPROBE] start color=(%.3f,%.3f,%.3f,%.3f) frames=%d size=%dx%d\n", cr,cg,cb,ca,frames,w,h);

    display = wl_display_connect(NULL);
    if (!display) { fprintf(stderr, "[WPROBE] wl_display_connect failed\n"); return 2; }
    fprintf(stderr, "[WPROBE] connected to wayland display\n");

    registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &registry_listener, NULL);
    wl_display_roundtrip(display);
    if (!compositor) { fprintf(stderr, "[WPROBE] no wl_compositor\n"); return 3; }
    if (!xdg_wm_base) { fprintf(stderr, "[WPROBE] no xdg_wm_base\n"); return 4; }

    surface = wl_compositor_create_surface(compositor);
    xdg_surface = xdg_wm_base_get_xdg_surface(xdg_wm_base, surface);
    xdg_surface_add_listener(xdg_surface, &xdg_surface_listener, NULL);
    xdg_toplevel = xdg_surface_get_toplevel(xdg_surface);
    xdg_toplevel_add_listener(xdg_toplevel, &xdg_toplevel_listener, NULL);
    xdg_toplevel_set_title(xdg_toplevel, "wayland-probe");
    wl_surface_commit(surface);
    while (!configured) {
        if (wl_display_dispatch(display) < 0) { fprintf(stderr, "[WPROBE] dispatch failed\n"); return 5; }
    }
    fprintf(stderr, "[WPROBE] xdg surface configured\n");

    egl_window = wl_egl_window_create(surface, w, h);
    EGLDisplay dpy = eglGetDisplay((EGLNativeDisplayType)display);
    if (dpy == EGL_NO_DISPLAY) { fprintf(stderr, "[WPROBE] eglGetDisplay failed\n"); return 6; }
    EGLint maj=0,min=0;
    if (!eglInitialize(dpy,&maj,&min)) { fprintf(stderr, "[WPROBE] eglInitialize failed 0x%x\n", eglGetError()); return 7; }
    fprintf(stderr, "[WPROBE] EGL %d.%d vendor=%s\n", maj,min, eglQueryString(dpy,EGL_VENDOR));
    eglBindAPI(EGL_OPENGL_ES_API);
    EGLint cfg_attribs[] = { EGL_SURFACE_TYPE,EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT, EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8, EGL_NONE };
    EGLConfig cfg; EGLint ncfg=0;
    if (!eglChooseConfig(dpy,cfg_attribs,&cfg,1,&ncfg) || ncfg<1) { fprintf(stderr, "[WPROBE] eglChooseConfig failed 0x%x\n", eglGetError()); return 8; }
    EGLSurface es = eglCreateWindowSurface(dpy,cfg,(EGLNativeWindowType)egl_window,NULL);
    if (es==EGL_NO_SURFACE){ fprintf(stderr,"[WPROBE] eglCreateWindowSurface failed 0x%x\n",eglGetError()); return 9; }
    EGLint ctxa[] = {EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
    EGLContext ctx = eglCreateContext(dpy,cfg,EGL_NO_CONTEXT,ctxa);
    if (ctx==EGL_NO_CONTEXT){ fprintf(stderr,"[WPROBE] eglCreateContext failed 0x%x\n",eglGetError()); return 10; }
    if (!eglMakeCurrent(dpy,es,es,ctx)){ fprintf(stderr,"[WPROBE] eglMakeCurrent failed 0x%x\n",eglGetError()); return 11; }
    fprintf(stderr, "[WPROBE] GL_RENDERER=%s\n", glGetString(GL_RENDERER));
    fprintf(stderr, "[WPROBE] GL_VERSION=%s\n", glGetString(GL_VERSION));

    for (int i=0;i<frames;i++){
        glViewport(0,0,w,h);
        glClearColor(cr,cg,cb,ca);
        glClear(GL_COLOR_BUFFER_BIT);
        if (i==0){
            unsigned char px[4]={0,0,0,0}; GLint vp[4]={0,0,0,0};
            glGetIntegerv(GL_VIEWPORT,vp);
            glReadPixels(vp[2]/2,vp[3]/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
            fprintf(stderr,"[WPROBE] readback_center rgba=%u,%u,%u,%u viewport=%d,%d,%d,%d\n",px[0],px[1],px[2],px[3],vp[0],vp[1],vp[2],vp[3]);
        }
        eglSwapBuffers(dpy,es);
        wl_display_dispatch_pending(display);
        if (i==0) fprintf(stderr,"[WPROBE] first swap done\n");
        usleep(16000);
    }
    fprintf(stderr, "[WPROBE] done\n");
    return 0;
}
