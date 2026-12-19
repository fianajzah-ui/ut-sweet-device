#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <gbm.h>
#include <drm/drm_fourcc.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include <xf86drm.h>
#include <xf86drmMode.h>

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>

static void logmsg(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fflush(stdout);
    va_list ap2;
    va_start(ap2, fmt);
    vfprintf(stderr, fmt, ap2);
    va_end(ap2);
}

static const char *fmt_name(uint32_t f) {
    static char s[5];
    s[0] = (char)(f & 0xff); s[1] = (char)((f>>8)&0xff); s[2] = (char)((f>>16)&0xff); s[3] = (char)((f>>24)&0xff); s[4]=0;
    return s;
}

static int find_connector(drmModeRes *res, drmModeConnector **out_conn, int drm_fd) {
    for (int i = 0; i < res->count_connectors; i++) {
        drmModeConnector *c = drmModeGetConnector(drm_fd, res->connectors[i]);
        if (!c) continue;
        logmsg("connector %u type=%u type_id=%u status=%d modes=%d encoders=%d\n",
               c->connector_id, c->connector_type, c->connector_type_id, c->connection, c->count_modes, c->count_encoders);
        if (c->connection == DRM_MODE_CONNECTED && c->count_modes > 0) {
            *out_conn = c;
            return 0;
        }
        drmModeFreeConnector(c);
    }
    return -1;
}

static int find_crtc(drmModeRes *res, drmModeConnector *conn, int drm_fd, uint32_t *out_crtc_id, drmModeCrtc **out_crtc) {
    /* try encoder's current crtc */
    if (conn->encoder_id) {
        drmModeEncoder *enc = drmModeGetEncoder(drm_fd, conn->encoder_id);
        if (enc) {
            if (enc->crtc_id) {
                drmModeCrtc *crtc = drmModeGetCrtc(drm_fd, enc->crtc_id);
                if (crtc) { *out_crtc_id = enc->crtc_id; *out_crtc = crtc; drmModeFreeEncoder(enc); return 0; }
            }
            drmModeFreeEncoder(enc);
        }
    }
    /* try any compatible */
    for (int i = 0; i < conn->count_encoders; i++) {
        drmModeEncoder *enc = drmModeGetEncoder(drm_fd, conn->encoders[i]);
        if (!enc) continue;
        for (int j = 0; j < res->count_crtcs; j++) {
            if (enc->possible_crtcs & (1 << j)) {
                drmModeCrtc *crtc = drmModeGetCrtc(drm_fd, res->crtcs[j]);
                if (crtc) { *out_crtc_id = res->crtcs[j]; *out_crtc = crtc; drmModeFreeEncoder(enc); return 0; }
            }
        }
        drmModeFreeEncoder(enc);
    }
    return -1;
}

static void egl_log_config(EGLDisplay dpy, EGLConfig cfg) {
    EGLint r=0,g=0,b=0,a=0,id=0,nvid=0,stype=0;
    eglGetConfigAttrib(dpy,cfg,EGL_RED_SIZE,&r);
    eglGetConfigAttrib(dpy,cfg,EGL_GREEN_SIZE,&g);
    eglGetConfigAttrib(dpy,cfg,EGL_BLUE_SIZE,&b);
    eglGetConfigAttrib(dpy,cfg,EGL_ALPHA_SIZE,&a);
    eglGetConfigAttrib(dpy,cfg,EGL_CONFIG_ID,&id);
    eglGetConfigAttrib(dpy,cfg,EGL_NATIVE_VISUAL_ID,&nvid);
    eglGetConfigAttrib(dpy,cfg,EGL_SURFACE_TYPE,&stype);
    logmsg("EGL config id=%d rgba=%d/%d/%d/%d native_visual_id=0x%x (%c%c%c%c) surface_type=0x%x\n",
           id,r,g,b,a,(unsigned)nvid,
           (char)(nvid&0xff),(char)((nvid>>8)&0xff),(char)((nvid>>16)&0xff),(char)((nvid>>24)&0xff),
           (unsigned)stype);
}

int main(int argc, char **argv) {
    int hold_seconds = 15;
    float cr=0.0f,cg=1.0f,cb=0.0f,ca=1.0f; /* default GREEN for GBM/EGL phase */
    const char *label="GREEN";
    if (argc > 1) hold_seconds = atoi(argv[1]);
    if (argc > 2) cr = atof(argv[2]);
    if (argc > 3) cg = atof(argv[3]);
    if (argc > 4) cb = atof(argv[4]);
    if (argc > 5) ca = atof(argv[5]);
    if (argc > 6) label = argv[6];
    const char *card = "/dev/dri/card0";
    logmsg("=== kms_gbm_probe (%s) ===\n", label);
    logmsg("card=%s hold_seconds=%d color=(%.2f,%.2f,%.2f,%.2f) label=%s\n", card, hold_seconds, cr,cg,cb,ca,label);

    int drm_fd = open(card, O_RDWR | O_CLOEXEC);
    if (drm_fd < 0) { logmsg("open(%s) failed: %s\n", card, strerror(errno)); return 2; }
    logmsg("drm_fd=%d opened\n", drm_fd);

    drmSetMaster(drm_fd); /* may fail if already master; not fatal */

    drmModeRes *res = drmModeGetResources(drm_fd);
    if (!res) { logmsg("drmModeGetResources failed: %s\n", strerror(errno)); return 3; }
    logmsg("connectors=%d crtcs=%d encoders=%d modes(min/max)=%ux%u..%ux%u\n",
           res->count_connectors, res->count_crtcs, res->count_encoders,
           res->min_width, res->min_height, res->max_width, res->max_height);

    drmModeConnector *conn = NULL;
    if (find_connector(res, &conn, drm_fd) != 0) { logmsg("no connected connector found\n"); return 4; }
    drmModeModeInfo mode = conn->modes[0];
    logmsg("chosen connector=%u mode=%s %ux%u %uHz flags=0x%x type=0x%x\n",
           conn->connector_id, mode.name, mode.hdisplay, mode.vdisplay, mode.vrefresh, mode.flags, mode.type);

    uint32_t crtc_id = 0; drmModeCrtc *old_crtc = NULL;
    if (find_crtc(res, conn, drm_fd, &crtc_id, &old_crtc) != 0) { logmsg("no CRTC found\n"); return 5; }
    logmsg("chosen crtc_id=%u old_fb=%u old_mode_valid=%d\n", crtc_id, old_crtc->buffer_id, old_crtc->mode_valid);

    struct gbm_device *gbm = gbm_create_device(drm_fd);
    if (!gbm) { logmsg("gbm_create_device failed\n"); return 6; }
    logmsg("gbm_device=%p backend=%s\n", (void*)gbm, gbm_device_get_backend_name(gbm));

    int use_linear = 0;
    if (argc > 7 && strcmp(argv[7], "linear") == 0) use_linear = 1;
    logmsg("use_linear=%d\n", use_linear);

    uint32_t gbm_fmt = GBM_FORMAT_XRGB8888;
    logmsg("gbm_format=XRGB8888 (0x%x %s)\n", gbm_fmt, fmt_name(gbm_fmt));
    struct gbm_surface *gs = NULL;
    if (use_linear) {
        const uint64_t mods[] = { DRM_FORMAT_MOD_LINEAR };
        gs = gbm_surface_create_with_modifiers(gbm, mode.hdisplay, mode.vdisplay, gbm_fmt, mods, 1);
        logmsg("gbm_surface_create_with_modifiers(LINEAR) -> %p\n", (void*)gs);
        if (!gs) {
            /* fallback: try GBM_BO_USE_LINEAR */
            gs = gbm_surface_create(gbm, mode.hdisplay, mode.vdisplay, gbm_fmt,
                GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING | GBM_BO_USE_LINEAR);
            logmsg("fallback gbm_surface_create(GBM_BO_USE_LINEAR) -> %p\n", (void*)gs);
        }
    } else {
        gs = gbm_surface_create(gbm, mode.hdisplay, mode.vdisplay, gbm_fmt,
            GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING);
    }
    if (!gs) {
        logmsg("gbm_surface_create XRGB8888 failed, trying ARGB8888\n");
        gbm_fmt = GBM_FORMAT_ARGB8888;
        logmsg("gbm_format=ARGB8888 (0x%x %s)\n", gbm_fmt, fmt_name(gbm_fmt));
        if (use_linear) {
            const uint64_t mods[] = { DRM_FORMAT_MOD_LINEAR };
            gs = gbm_surface_create_with_modifiers(gbm, mode.hdisplay, mode.vdisplay, gbm_fmt, mods, 1);
        } else {
            gs = gbm_surface_create(gbm, mode.hdisplay, mode.vdisplay, gbm_fmt,
                GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING);
        }
    }
    if (!gs) { logmsg("gbm_surface_create failed\n"); return 7; }
    logmsg("gbm_surface=%p\n", (void*)gs);

    EGLDisplay dpy = eglGetDisplay((EGLNativeDisplayType)gbm);
    if (dpy == EGL_NO_DISPLAY) { logmsg("eglGetDisplay failed\n"); return 8; }
    EGLint major=0, minor=0;
    if (!eglInitialize(dpy, &major, &minor)) { logmsg("eglInitialize failed err=0x%x\n", eglGetError()); return 9; }
    logmsg("EGL initialized %d.%d\n", major, minor);
    logmsg("EGL_VENDOR=%s\n", eglQueryString(dpy, EGL_VENDOR));
    logmsg("EGL_VERSION=%s\n", eglQueryString(dpy, EGL_VERSION));
    logmsg("EGL_CLIENT_APIS=%s\n", eglQueryString(dpy, EGL_CLIENT_APIS));

    eglBindAPI(EGL_OPENGL_ES_API);
    /* enumerate ALL configs and log them, then pick one matching gbm format */
    EGLint total = 0;
    eglGetConfigs(dpy, NULL, 0, &total);
    logmsg("EGL total configs=%d\n", total);
    EGLConfig *all = (EGLConfig*)calloc(total > 0 ? total : 1, sizeof(EGLConfig));
    EGLint got = 0;
    eglGetConfigs(dpy, all, total, &got);
    logmsg("EGL configs listed=%d (looking for gbm_fmt=0x%x)\n", got, gbm_fmt);
    EGLConfig cfg = NULL; EGLint ncfg = 0;
    for (int i = 0; i < got; i++) {
        EGLint r=0,g=0,b=0,a=0,id=0,nvid=0,stype=0,rt=0;
        eglGetConfigAttrib(dpy,all[i],EGL_RED_SIZE,&r);
        eglGetConfigAttrib(dpy,all[i],EGL_GREEN_SIZE,&g);
        eglGetConfigAttrib(dpy,all[i],EGL_BLUE_SIZE,&b);
        eglGetConfigAttrib(dpy,all[i],EGL_ALPHA_SIZE,&a);
        eglGetConfigAttrib(dpy,all[i],EGL_CONFIG_ID,&id);
        eglGetConfigAttrib(dpy,all[i],EGL_NATIVE_VISUAL_ID,&nvid);
        eglGetConfigAttrib(dpy,all[i],EGL_SURFACE_TYPE,&stype);
        eglGetConfigAttrib(dpy,all[i],EGL_RENDERABLE_TYPE,&rt);
        int is_window = (stype & EGL_WINDOW_BIT) != 0;
        int is_gles2 = (rt & EGL_OPENGL_ES2_BIT) != 0;
        int match_fmt = ((uint32_t)nvid == gbm_fmt);
        logmsg("  cfg[%d] id=%d rgba=%d/%d/%d/%d nvid=0x%x(%c%c%c%c) stype=0x%x win=%d gles2=%d match_fmt=%d\n",
               i,id,r,g,b,a,(unsigned)nvid,
               (char)(nvid&0xff),(char)((nvid>>8)&0xff),(char)((nvid>>16)&0xff),(char)((nvid>>24)&0xff),
               (unsigned)stype,is_window,is_gles2,match_fmt);
        if (!cfg && is_window && is_gles2 && match_fmt) {
            cfg = all[i];
            logmsg("  -> SELECTED cfg id=%d (matches gbm_fmt)\n", id);
        }
    }
    if (!cfg) {
        logmsg("NO window+gles2 config matching gbm_fmt=0x%x; trying any window+gles2 config\n", gbm_fmt);
        for (int i = 0; i < got; i++) {
            EGLint stype=0,rt=0; eglGetConfigAttrib(dpy,all[i],EGL_SURFACE_TYPE,&stype); eglGetConfigAttrib(dpy,all[i],EGL_RENDERABLE_TYPE,&rt);
            if ((stype & EGL_WINDOW_BIT) && (rt & EGL_OPENGL_ES2_BIT)) { cfg = all[i]; logmsg("  -> FALLBACK cfg (no format match)\n"); break; }
        }
    }
    free(all);
    ncfg = cfg ? 1 : 0;
    if (ncfg < 1) {
        logmsg("no usable EGL config found\n");
        return 10;
    }
    logmsg("eglChooseConfig(final) ncfg=%d\n", ncfg);
    egl_log_config(dpy, cfg);

    EGLSurface surf = eglCreateWindowSurface(dpy, cfg, (EGLNativeWindowType)gs, NULL);
    if (surf == EGL_NO_SURFACE) { logmsg("eglCreateWindowSurface failed err=0x%x\n", eglGetError()); return 11; }
    logmsg("EGLSurface=%p\n", (void*)surf);

    EGLint ctx_attribs[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    EGLContext ctx = eglCreateContext(dpy, cfg, EGL_NO_CONTEXT, ctx_attribs);
    if (ctx == EGL_NO_CONTEXT) { logmsg("eglCreateContext failed err=0x%x\n", eglGetError()); return 12; }
    if (!eglMakeCurrent(dpy, surf, surf, ctx)) { logmsg("eglMakeCurrent failed err=0x%x\n", eglGetError()); return 13; }
    logmsg("eglMakeCurrent ok\n");
    logmsg("GL_VENDOR=%s\n", (const char*)glGetString(GL_VENDOR));
    logmsg("GL_RENDERER=%s\n", (const char*)glGetString(GL_RENDERER));
    logmsg("GL_VERSION=%s\n", (const char*)glGetString(GL_VERSION));

    glViewport(0, 0, mode.hdisplay, mode.vdisplay);
    glClearColor(cr,cg,cb,ca);
    glClear(GL_COLOR_BUFFER_BIT);
    glFinish();
    logmsg("glClear(%s %.2f,%.2f,%.2f,%.2f) + glFinish done\n", label,cr,cg,cb,ca);

    if (!eglSwapBuffers(dpy, surf)) { logmsg("eglSwapBuffers failed err=0x%x\n", eglGetError()); return 14; }
    logmsg("eglSwapBuffers ok\n");

    struct gbm_bo *bo = gbm_surface_lock_front_buffer(gs);
    if (!bo) { logmsg("gbm_surface_lock_front_buffer failed\n"); return 15; }
    uint32_t handle = gbm_bo_get_handle(bo).u32;
    uint32_t stride = gbm_bo_get_stride(bo);
    uint32_t width = gbm_bo_get_width(bo);
    uint32_t height = gbm_bo_get_height(bo);
    uint32_t bo_fmt = gbm_bo_get_format(bo);
    logmsg("bo handle=%u stride=%u width=%u height=%u format=0x%x (%s)\n", handle, stride, width, height, bo_fmt, fmt_name(bo_fmt));

    uint32_t fb_id = 0;
    int ret = drmModeAddFB(drm_fd, width, height, 24, 32, stride, handle, &fb_id);
    if (ret) {
        logmsg("drmModeAddFB failed: %s (%d), trying AddFB2\n", strerror(errno), errno);
        uint32_t handles[4] = {handle,0,0,0};
        uint32_t strides[4] = {stride,0,0,0};
        uint32_t offsets[4] = {0,0,0,0};
        ret = drmModeAddFB2(drm_fd, width, height, bo_fmt, handles, strides, offsets, &fb_id, 0);
        if (ret) { logmsg("drmModeAddFB2 failed: %s (%d)\n", strerror(errno), errno); return 16; }
    }
    logmsg("fb_id=%u added\n", fb_id);

    ret = drmModeSetCrtc(drm_fd, crtc_id, fb_id, 0, 0, &conn->connector_id, 1, &mode);
    if (ret) { logmsg("drmModeSetCrtc failed: %s (%d)\n", strerror(-ret), -ret); return 17; }
    logmsg("drmModeSetCrtc OK ret=%d (%s should be visible now)\n", ret, label);
    /* read back CRTC state */
    drmModeCrtc *cur = drmModeGetCrtc(drm_fd, crtc_id);
    if (cur) {
        logmsg("CRTC_READBACK id=%u fb_id=%u x=%u y=%u width=%u height=%u mode_valid=%d\n",
               cur->crtc_id, cur->buffer_id, cur->x, cur->y, cur->width, cur->height, cur->mode_valid);
        if (cur->mode_valid) logmsg("CRTC_READBACK mode=%s %ux%u %uHz\n", cur->mode.name, cur->mode.hdisplay, cur->mode.vdisplay, cur->mode.vrefresh);
        drmModeFreeCrtc(cur);
    } else {
        logmsg("CRTC_READBACK failed\n");
    }
    drmModeConnector *conn2 = drmModeGetConnector(drm_fd, conn->connector_id);
    if (conn2) { logmsg("CONNECTOR_READBACK id=%u status=%d (1=connected) encoder_id=%u mm=%ux%u\n", conn2->connector_id, conn2->connection, conn2->encoder_id, conn2->mmWidth, conn2->mmHeight); drmModeFreeConnector(conn2); }

    logmsg("HOLD_START epoch=%ld\n", (long)time(NULL));
    for (int i = 0; i < hold_seconds; i++) {
        sleep(1);
        if (i == 0 || i == hold_seconds-1 || (i % 5) == 4) {
            drmModeCrtc *c = drmModeGetCrtc(drm_fd, crtc_id);
            if (c) { logmsg("holding... %d/%d crtc_fb=%u mode_valid=%d\n", i+1, hold_seconds, c->buffer_id, c->mode_valid); drmModeFreeCrtc(c); }
            else { logmsg("holding... %d/%d (crtc read failed)\n", i+1, hold_seconds); }
        } else {
            logmsg("holding... %d/%d\n", i+1, hold_seconds);
        }
    }
    logmsg("HOLD_END epoch=%ld\n", (long)time(NULL));
    logmsg("restoring original crtc\n");
    if (old_crtc) {
        drmModeSetCrtc(drm_fd, crtc_id, old_crtc->buffer_id, old_crtc->x, old_crtc->y,
                       &conn->connector_id, 1, &old_crtc->mode);
    }
    drmModeRmFB(drm_fd, fb_id);
    gbm_surface_release_buffer(gs, bo);
    eglDestroySurface(dpy, surf);
    gbm_surface_destroy(gs);
    eglDestroyContext(dpy, ctx);
    eglTerminate(dpy);
    gbm_device_destroy(gbm);
    drmModeFreeCrtc(old_crtc);
    drmModeFreeConnector(conn);
    drmModeFreeResources(res);
    close(drm_fd);
    logmsg("=== done ===\n");
    return 0;
}
