#define _GNU_SOURCE
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <gbm.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <drm_fourcc.h>
#include <sys/stat.h>

static PFNGLEGLIMAGETARGETTEXTURE2DOESPROC p_glEGLImageTargetTexture2DOES;
static PFNEGLCREATEIMAGEKHRPROC p_eglCreateImageKHR;
static PFNEGLDESTROYIMAGEKHRPROC p_eglDestroyImageKHR;
static PFNEGLGETPLATFORMDISPLAYEXTPROC p_eglGetPlatformDisplayEXT;
typedef void (*PFN_glGetTexLevelParameteriv_local)(GLenum target, GLint level, GLenum pname, GLint *params);
static PFN_glGetTexLevelParameteriv_local p_glGetTexLevelParameteriv;
#ifndef GL_TEXTURE_WIDTH
#define GL_TEXTURE_WIDTH 0x1000
#endif
#ifndef GL_TEXTURE_HEIGHT
#define GL_TEXTURE_HEIGHT 0x1001
#endif
#ifndef GL_TEXTURE_INTERNAL_FORMAT
#define GL_TEXTURE_INTERNAL_FORMAT 0x1003
#endif


static int run_one(EGLDisplay dpy, EGLContext ctx, const char *label, struct gbm_bo *bo, int prime_fd) {
    fprintf(stderr, "\n[REPRO] === %s ===\n", label);
    if (!eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx)) {
        fprintf(stderr, "[REPRO] eglMakeCurrent failed 0x%x\n", eglGetError());
        return 1;
    }
    const char *ver = (const char*)glGetString(GL_VERSION);
    const char *ren = (const char*)glGetString(GL_RENDERER);
    fprintf(stderr, "[REPRO] GL_VERSION=%s\n", ver?ver:"(null)");
    fprintf(stderr, "[REPRO] GL_RENDERER=%s\n", ren?ren:"(null)");

    uint32_t w = gbm_bo_get_width(bo);
    uint32_t h = gbm_bo_get_height(bo);
    uint32_t stride = gbm_bo_get_stride(bo);
    uint32_t fmt = gbm_bo_get_format(bo);
    fprintf(stderr, "[REPRO] bo w=%u h=%u stride=%u format=0x%x fd=%d\n", w,h,stride,fmt,prime_fd);

    const EGLint attrs[] = {
        EGL_WIDTH, (EGLint)w,
        EGL_HEIGHT, (EGLint)h,
        EGL_LINUX_DRM_FOURCC_EXT, (EGLint)fmt,
        EGL_DMA_BUF_PLANE0_FD_EXT, prime_fd,
        EGL_DMA_BUF_PLANE0_OFFSET_EXT, 0,
        EGL_DMA_BUF_PLANE0_PITCH_EXT, (EGLint)stride,
        EGL_NONE
    };
    EGLImageKHR img = p_eglCreateImageKHR(dpy, EGL_NO_CONTEXT, EGL_LINUX_DMA_BUF_EXT, NULL, attrs);
    fprintf(stderr, "[REPRO] eglCreateImageKHR=%p eglError=0x%x\n", (void*)img, (unsigned)eglGetError());
    if (!img) return 2;

    GLuint tex=0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    fprintf(stderr, "[REPRO] tex=%u\n", tex);
    glGetError();
    p_glEGLImageTargetTexture2DOES(GL_TEXTURE_2D, img);
    GLenum errTarget = glGetError();
    GLint tw=-2, th=-2, tfmt=-2;
    if (p_glGetTexLevelParameteriv) {
        p_glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &tw);
        p_glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &th);
        p_glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &tfmt);
    } else {
        fprintf(stderr, "[REPRO] glGetTexLevelParameteriv not available\n");
    }
    GLenum errQuery = glGetError();
    fprintf(stderr, "[REPRO] errAfterTarget=0x%x level0=%dx%d fmt0=0x%x errAfterQuery=0x%x\n",
        (unsigned)errTarget, tw, th, (unsigned)tfmt, (unsigned)errQuery);

    /* try FBO readback */
    GLuint fbo=0; glGenFramebuffers(1,&fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    GLenum fb = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    fprintf(stderr, "[REPRO] fbStatus=0x%x\n", (unsigned)fb);
    if (fb == GL_FRAMEBUFFER_COMPLETE) {
        unsigned char px[4]={9,9,9,9};
        glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,px);
        fprintf(stderr, "[REPRO] readback=%u,%u,%u,%u glError=0x%x\n", px[0],px[1],px[2],px[3], (unsigned)glGetError());
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1,&fbo);
    glDeleteTextures(1,&tex);
    p_eglDestroyImageKHR(dpy, img);
    return (tw==(int)w && th==(int)h) ? 0 : 3;
}

int main(void) {
    const char *nodes[] = {"/dev/dri/renderD128","/dev/dri/card0","/dev/dri/renderD129",NULL};
    int fd=-1; const char *used=NULL;
    for (int i=0; nodes[i]; i++){ fd=open(nodes[i], O_RDWR|O_CLOEXEC); if(fd>=0){used=nodes[i]; break;} }
    if (fd<0) { perror("[REPRO] no drm node"); return 10; }
    fprintf(stderr, "[REPRO] using drm node %s\n", used);

    struct gbm_device *gbm = gbm_create_device(fd);
    if (!gbm) { fprintf(stderr, "[REPRO] gbm_create_device failed\n"); return 11; }

    struct gbm_bo *bo = gbm_bo_create(gbm, 64, 64, GBM_FORMAT_ARGB8888, GBM_BO_USE_LINEAR|GBM_BO_USE_RENDERING);
    if (!bo) { fprintf(stderr, "[REPRO] gbm_bo_create failed\n"); return 12; }
    int prime_fd = gbm_bo_get_fd(bo);
    fprintf(stderr, "[REPRO] prime_fd=%d\n", prime_fd);

    p_eglGetPlatformDisplayEXT = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    EGLDisplay dpy = EGL_NO_DISPLAY;
    if (p_eglGetPlatformDisplayEXT)
        dpy = p_eglGetPlatformDisplayEXT(EGL_PLATFORM_GBM_MESA, gbm, NULL);
    if (dpy == EGL_NO_DISPLAY) dpy = eglGetDisplay((EGLNativeDisplayType)gbm);
    fprintf(stderr, "[REPRO] gbm dpy=%p\n", (void*)dpy);
    int init_ok = (dpy != EGL_NO_DISPLAY) && eglInitialize(dpy, NULL, NULL);
    fprintf(stderr, "[REPRO] gbm eglInitialize ok=%d err=0x%x\n", init_ok, (unsigned)eglGetError());
    EGLDisplay surf_dpy = EGL_NO_DISPLAY;
    if (p_eglGetPlatformDisplayEXT) {
        surf_dpy = p_eglGetPlatformDisplayEXT(0x31DD /*EGL_PLATFORM_SURFACELESS_MESA*/, EGL_DEFAULT_DISPLAY, NULL);
        fprintf(stderr, "[REPRO] surfaceless dpy=%p\n", (void*)surf_dpy);
        if (surf_dpy != EGL_NO_DISPLAY) {
            EGLint mj=0,mn=0; 
            if (eglInitialize(surf_dpy, &mj, &mn)) fprintf(stderr, "[REPRO] surfaceless initialized %d.%d\n", mj,mn);
            else fprintf(stderr, "[REPRO] surfaceless init failed 0x%x\n", (unsigned)eglGetError());
        }
    }
    if (!init_ok) {
        if (surf_dpy == EGL_NO_DISPLAY) return 13;
        dpy = surf_dpy; /* use surfaceless for contexts too */
        init_ok = 1;
    }

    const char *exts = eglQueryString(dpy, EGL_EXTENSIONS);
    fprintf(stderr, "[REPRO] EGL_EXTENSIONS has dma_buf_import=%s\n", (exts && strstr(exts,"EGL_EXT_image_dma_buf_import"))?"yes":"no");
    p_eglCreateImageKHR = (PFNEGLCREATEIMAGEKHRPROC)eglGetProcAddress("eglCreateImageKHR");
    p_eglDestroyImageKHR = (PFNEGLDESTROYIMAGEKHRPROC)eglGetProcAddress("eglDestroyImageKHR");
    p_glEGLImageTargetTexture2DOES = (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)eglGetProcAddress("glEGLImageTargetTexture2DOES");
    p_glGetTexLevelParameteriv = (PFN_glGetTexLevelParameteriv_local)eglGetProcAddress("glGetTexLevelParameteriv");
    fprintf(stderr, "[REPRO] procs create=%p destroy=%p target=%p\n", (void*)p_eglCreateImageKHR,(void*)p_eglDestroyImageKHR,(void*)p_glEGLImageTargetTexture2DOES);
    if (!p_eglCreateImageKHR || !p_glEGLImageTargetTexture2DOES) return 14;

    /* pick display that has configs */
    EGLDisplay cdpy = dpy;
    static const EGLint gles_cfg[] = { EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE };
    EGLConfig cfg=NULL; EGLint n=0;
    eglChooseConfig(cdpy, gles_cfg, &cfg, 1, &n);
    fprintf(stderr, "[REPRO] gles cfg n=%d on gbm dpy\n", n);
    if (n==0 && surf_dpy != EGL_NO_DISPLAY) {
        cdpy = surf_dpy;
        eglChooseConfig(cdpy, gles_cfg, &cfg, 1, &n);
        fprintf(stderr, "[REPRO] gles cfg n=%d on surfaceless dpy\n", n);
    }
    static const EGLint gles_ctx[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    EGLContext gles = EGL_NO_CONTEXT;
    if (n>0) gles = eglCreateContext(cdpy, cfg, EGL_NO_CONTEXT, gles_ctx);
    fprintf(stderr, "[REPRO] gles ctx=%p err=0x%x (dpy=%p)\n", (void*)gles, (unsigned)eglGetError(), (void*)cdpy);

    /* desktop GL context */
    eglBindAPI(EGL_OPENGL_API);
    static const EGLint gl_cfg[] = { EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE };
    EGLConfig cfg2=NULL; n=0;
    EGLDisplay cdpy2 = dpy;
    eglChooseConfig(cdpy2, gl_cfg, &cfg2, 1, &n);
    fprintf(stderr, "[REPRO] desktop cfg n=%d on gbm dpy\n", n);
    if (n==0 && surf_dpy != EGL_NO_DISPLAY) {
        cdpy2 = surf_dpy;
        eglChooseConfig(cdpy2, gl_cfg, &cfg2, 1, &n);
        fprintf(stderr, "[REPRO] desktop cfg n=%d on surfaceless dpy\n", n);
    }
    EGLContext desktop = EGL_NO_CONTEXT;
    if (n>0) desktop = eglCreateContext(cdpy2, cfg2, EGL_NO_CONTEXT, NULL);
    fprintf(stderr, "[REPRO] desktop ctx=%p err=0x%x (dpy=%p)\n", (void*)desktop, (unsigned)eglGetError(), (void*)cdpy2);
    eglBindAPI(EGL_OPENGL_ES_API);

    int rg=99, rd=99;
    if (gles != EGL_NO_CONTEXT) rg = run_one(cdpy, gles, "GLES2", bo, prime_fd);
    else fprintf(stderr, "[REPRO] skipping GLES2 (no context)\n");
    eglBindAPI(EGL_OPENGL_API);
    if (desktop != EGL_NO_CONTEXT) rd = run_one(cdpy2, desktop, "DESKTOP_GL", bo, prime_fd);
    else fprintf(stderr, "[REPRO] skipping DESKTOP_GL (no context)\n");

    fprintf(stderr, "\n[REPRO] RESULT gles=%d desktop=%d\n", rg, rd);
    return 0;
}
