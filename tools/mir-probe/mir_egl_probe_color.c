#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <stdlib.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <mir_toolkit/mir_client_library.h>

static void perr(const char *stage) {
    fprintf(stderr, "[PROBE] %s: eglGetError=0x%x\n", stage, (unsigned)eglGetError());
    fflush(stderr);
}

int main(int argc, char **argv) {
    const char *name = (argc > 1) ? argv[1] : "egl-probe";
    fprintf(stderr, "[PROBE] start name=%s\n", name); fflush(stderr);

    MirConnection *conn = mir_connect_sync(NULL, name);
    if (!conn || !mir_connection_is_valid(conn)) {
        fprintf(stderr, "[PROBE] mir_connect_sync failed: %s\n",
                conn ? mir_connection_get_error_message(conn) : "(null)");
        return 1;
    }
    fprintf(stderr, "[PROBE] connected\n"); fflush(stderr);

    unsigned int nformats = 0;
    MirPixelFormat formats[32];
    memset(formats, 0, sizeof(formats));
    mir_connection_get_available_surface_formats(conn, formats, 32, &nformats);
    fprintf(stderr, "[PROBE] available surface formats: %u\n", nformats);
    for (unsigned int i = 0; i < nformats && i < 32; i++)
        fprintf(stderr, "[PROBE]   format[%u]=%d (0x%x)\n", i, (int)formats[i], (unsigned)formats[i]);
    fflush(stderr);

    MirPixelFormat chosen = mir_pixel_format_invalid;
    /* prefer xrgb_8888 then argb_8888 then first */
    for (unsigned int i = 0; i < nformats; i++) if (formats[i] == mir_pixel_format_xrgb_8888) { chosen = formats[i]; break; }
    if (chosen == mir_pixel_format_invalid)
        for (unsigned int i = 0; i < nformats; i++) if (formats[i] == mir_pixel_format_argb_8888) { chosen = formats[i]; break; }
    if (chosen == mir_pixel_format_invalid && nformats > 0) chosen = formats[0];
    fprintf(stderr, "[PROBE] chosen format=%d (0x%x)\n", (int)chosen, (unsigned)chosen); fflush(stderr);

    MirSurfaceSpec *spec = mir_connection_create_spec_for_normal_surface(conn, 400, 400, chosen);
    if (!spec) { fprintf(stderr, "[PROBE] create_spec failed\n"); return 1; }
    mir_surface_spec_set_name(spec, name);
    MirSurface *surface = mir_surface_create_sync(spec);
    mir_surface_spec_release(spec);
    if (!surface || !mir_surface_is_valid(surface)) {
        fprintf(stderr, "[PROBE] surface create failed: %s\n",
                surface ? mir_surface_get_error_message(surface) : "(null)");
        return 1;
    }
    fprintf(stderr, "[PROBE] surface created\n"); fflush(stderr);

    MirBufferStream *bs = mir_surface_get_buffer_stream(surface);
    fprintf(stderr, "[PROBE] buffer_stream=%p\n", (void*)bs); fflush(stderr);

    EGLNativeDisplayType ndpy = (EGLNativeDisplayType)mir_connection_get_egl_native_display(conn);
    EGLDisplay dpy = eglGetDisplay(ndpy);
    if (dpy == EGL_NO_DISPLAY) { perr("eglGetDisplay"); return 1; }
    EGLint maj=0,min=0;
    if (!eglInitialize(dpy, &maj, &min)) { perr("eglInitialize"); return 1; }
    fprintf(stderr, "[PROBE] EGL initialized %d.%d\n", maj, min);

    EGLint cfg_attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };
    EGLConfig cfg=NULL; EGLint ncfg=0;
    if (!eglChooseConfig(dpy, cfg_attribs, &cfg, 1, &ncfg) || ncfg == 0) {
        perr("eglChooseConfig RGBA8");
        /* retry without alpha */
        EGLint cfg2[] = { EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
                          EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8, EGL_NONE };
        if (!eglChooseConfig(dpy, cfg2, &cfg, 1, &ncfg) || ncfg == 0) { perr("eglChooseConfig RGB8"); return 1; }
    }
    fprintf(stderr, "[PROBE] EGLConfig chosen ncfg=%d\n", ncfg); fflush(stderr);

    EGLNativeWindowType nw = (EGLNativeWindowType)mir_buffer_stream_get_egl_native_window(bs);
    fprintf(stderr, "[PROBE] native_window=%p\n", (void*)nw); fflush(stderr);
    EGLSurface esurf = eglCreateWindowSurface(dpy, cfg, nw, NULL);
    if (esurf == EGL_NO_SURFACE) { perr("eglCreateWindowSurface"); return 1; }
    fprintf(stderr, "[PROBE] EGLSurface created\n"); fflush(stderr);

    EGLint ctx_attribs[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    EGLContext ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctx_attribs);
    if (ctx == EGL_NO_CONTEXT) { perr("eglCreateContext"); return 1; }
    if (!eglMakeCurrent(dpy, esurf, esurf, ctx)) { perr("eglMakeCurrent"); return 1; }
    fprintf(stderr, "[PROBE] context current\n"); fflush(stderr);

    float cr=0.0f,cg=0.0f,cb=1.0f,ca=1.0f; /* default BLUE */
    if (argc>1) cr=(float)atof(argv[1]);
    if (argc>2) cg=(float)atof(argv[2]);
    if (argc>3) cb=(float)atof(argv[3]);
    if (argc>4) ca=(float)atof(argv[4]);
    int frames = 300;
    if (argc>5) frames=atoi(argv[5]);
    fprintf(stderr, "[PROBE] color=(%.3f,%.3f,%.3f,%.3f) frames=%d\n", cr,cg,cb,ca,frames); fflush(stderr);
    /* log chosen EGL config details */
    { EGLint rid=0,r=0,g=0,b=0,a=0,nvid=0,stype=0; 
      eglGetConfigAttrib(dpy,cfg,EGL_CONFIG_ID,&rid);
      eglGetConfigAttrib(dpy,cfg,EGL_RED_SIZE,&r);
      eglGetConfigAttrib(dpy,cfg,EGL_GREEN_SIZE,&g);
      eglGetConfigAttrib(dpy,cfg,EGL_BLUE_SIZE,&b);
      eglGetConfigAttrib(dpy,cfg,EGL_ALPHA_SIZE,&a);
      eglGetConfigAttrib(dpy,cfg,EGL_NATIVE_VISUAL_ID,&nvid);
      eglGetConfigAttrib(dpy,cfg,EGL_SURFACE_TYPE,&stype);
      fprintf(stderr,"[PROBE] chosen EGLConfig id=%d rgba=%d/%d/%d/%d nvid=0x%x stype=0x%x\n", rid,r,g,b,a,(unsigned)nvid,(unsigned)stype); fflush(stderr);
    }
    for (int i = 0; i < frames; i++) {
        glClearColor(cr,cg,cb,ca);
        glClear(GL_COLOR_BUFFER_BIT);
        /* readback before first swap */
        if (i == 0) {
            unsigned char px[4] = {0,0,0,0};
            GLint vp[4] = {0,0,0,0};
            glGetIntegerv(GL_VIEWPORT, vp);
            glReadPixels(vp[2]/2, vp[3]/2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
            fprintf(stderr, "[PROBE] readback_center rgba=%u,%u,%u,%u viewport=%d,%d,%d,%d\n", px[0],px[1],px[2],px[3], vp[0],vp[1],vp[2],vp[3]);
            fflush(stderr);
        }
        eglSwapBuffers(dpy, esurf);
        if (i == 0) { fprintf(stderr, "[PROBE] first swap done\n"); fflush(stderr); }
        usleep(16000);
    }
    fprintf(stderr, "[PROBE] done\n"); fflush(stderr);
    mir_surface_release_sync(surface);
    mir_connection_release(conn);
    return 0;
}
