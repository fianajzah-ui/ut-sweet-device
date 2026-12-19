#define _GNU_SOURCE
#include <errno.h>
#include <stdarg.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <drm/drm.h>
#include <drm/drm_mode.h>
#include <xf86drm.h>
#include <xf86drmMode.h>

static void logmsg(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); vfprintf(stdout, fmt, ap); va_end(ap); fflush(stdout);
    va_list ap2; va_start(ap2, fmt); vfprintf(stderr, fmt, ap2); va_end(ap2);
}
static int find_connector(drmModeRes *res, drmModeConnector **out_conn, int fd) {
    for (int i = 0; i < res->count_connectors; i++) {
        drmModeConnector *c = drmModeGetConnector(fd, res->connectors[i]);
        if (!c) continue;
        logmsg("connector %u type=%u status=%d modes=%d\n", c->connector_id, c->connector_type, c->connection, c->count_modes);
        if (c->connection == DRM_MODE_CONNECTED && c->count_modes > 0) { *out_conn = c; return 0; }
        drmModeFreeConnector(c);
    }
    return -1;
}
static int find_crtc(drmModeRes *res, drmModeConnector *conn, int fd, uint32_t *out_crtc_id, drmModeCrtc **out_crtc) {
    if (conn->encoder_id) {
        drmModeEncoder *enc = drmModeGetEncoder(fd, conn->encoder_id);
        if (enc) {
            if (enc->crtc_id) { drmModeCrtc *crtc = drmModeGetCrtc(fd, enc->crtc_id); if (crtc) { *out_crtc_id=enc->crtc_id; *out_crtc=crtc; drmModeFreeEncoder(enc); return 0; } }
            drmModeFreeEncoder(enc);
        }
    }
    for (int i=0;i<conn->count_encoders;i++) {
        drmModeEncoder *enc = drmModeGetEncoder(fd, conn->encoders[i]); if(!enc) continue;
        for (int j=0;j<res->count_crtcs;j++) if (enc->possible_crtcs & (1<<j)) { drmModeCrtc *crtc = drmModeGetCrtc(fd,res->crtcs[j]); if(crtc){*out_crtc_id=res->crtcs[j];*out_crtc=crtc;drmModeFreeEncoder(enc);return 0;} }
        drmModeFreeEncoder(enc);
    }
    return -1;
}
int main(int argc,char**argv){
    int hold=10; if(argc>1) hold=atoi(argv[1]);
    const char *card="/dev/dri/card0";
    logmsg("=== kms_dumb_red (CPU dumb buffer, no GPU, no Mir) ===\n");
    logmsg("card=%s hold=%d\n",card,hold);
    int fd=open(card,O_RDWR|O_CLOEXEC); if(fd<0){logmsg("open failed: %s\n",strerror(errno)); return 2;}
    drmSetMaster(fd);
    drmModeRes *res=drmModeGetResources(fd); if(!res){logmsg("drmModeGetResources failed\n"); return 3;}
    drmModeConnector *conn=NULL; if(find_connector(res,&conn,fd)!=0){logmsg("no connector\n"); return 4;}
    drmModeModeInfo mode=conn->modes[0];
    logmsg("chosen connector=%u mode=%s %ux%u %uHz\n",conn->connector_id,mode.name,mode.hdisplay,mode.vdisplay,mode.vrefresh);
    uint32_t crtc_id=0; drmModeCrtc *old_crtc=NULL; if(find_crtc(res,conn,fd,&crtc_id,&old_crtc)!=0){logmsg("no crtc\n");return 5;}
    logmsg("crtc_id=%u old_fb=%u\n",crtc_id,old_crtc?old_crtc->buffer_id:0);

    struct drm_mode_create_dumb creq; memset(&creq,0,sizeof(creq));
    creq.width=mode.hdisplay; creq.height=mode.vdisplay; creq.bpp=32;
    if(ioctl(fd,DRM_IOCTL_MODE_CREATE_DUMB,&creq)<0){logmsg("CREATE_DUMB failed: %s\n",strerror(errno)); return 6;}
    logmsg("dumb handle=%u pitch=%u size=%llu\n",creq.handle,creq.pitch,(unsigned long long)creq.size);

    uint32_t fb_id=0;
    int ret=drmModeAddFB(fd, creq.width, creq.height, 24, 32, creq.pitch, creq.handle, &fb_id);
    if(ret){logmsg("AddFB failed: %s (%d)\n",strerror(errno),errno); return 7;}
    logmsg("fb_id=%u\n",fb_id);

    struct drm_mode_map_dumb mreq; memset(&mreq,0,sizeof(mreq)); mreq.handle=creq.handle;
    if(ioctl(fd,DRM_IOCTL_MODE_MAP_DUMB,&mreq)<0){logmsg("MAP_DUMB failed: %s\n",strerror(errno)); return 8;}
    uint32_t *map = mmap(0, creq.size, PROT_READ|PROT_WRITE, MAP_SHARED, fd, mreq.offset);
    if(map==MAP_FAILED){logmsg("mmap failed: %s\n",strerror(errno)); return 9;}
    /* fill red XRGB8888: 0x00FF0000 */
    for(uint32_t y=0;y<creq.height;y++){
        for(uint32_t x=0;x<creq.width;x++){
            map[y*(creq.pitch/4)+x] = 0x00FF0000;
        }
    }
    munmap(map, creq.size);
    logmsg("CPU filled RED XRGB8888 0x00FF0000\n");

    ret = drmModeSetCrtc(fd, crtc_id, fb_id, 0,0, &conn->connector_id, 1, &mode);
    if(ret){logmsg("drmModeSetCrtc failed: %s (%d)\n",strerror(-ret),-ret); return 10;}
    logmsg("drmModeSetCrtc OK ret=%d (RED DUMB should be visible)\n",ret);
    drmModeCrtc *cur=drmModeGetCrtc(fd,crtc_id);
    if(cur){logmsg("CRTC_READBACK fb_id=%u mode_valid=%d mode=%s\n",cur->buffer_id,cur->mode_valid,cur->mode_valid?cur->mode.name:"(none)"); drmModeFreeCrtc(cur);}
    logmsg("HOLD_START epoch=%ld\n",(long)time(NULL));
    for(int i=0;i<hold;i++){ sleep(1); logmsg("holding... %d/%d\n",i+1,hold); }
    logmsg("HOLD_END epoch=%ld\n",(long)time(NULL));

    if(old_crtc){ drmModeSetCrtc(fd,crtc_id,old_crtc->buffer_id,old_crtc->x,old_crtc->y,&conn->connector_id,1,&old_crtc->mode); drmModeFreeCrtc(old_crtc); }
    drmModeRmFB(fd,fb_id);
    struct drm_mode_destroy_dumb dreq; memset(&dreq,0,sizeof(dreq)); dreq.handle=creq.handle; ioctl(fd,DRM_IOCTL_MODE_DESTROY_DUMB,&dreq);
    drmModeFreeConnector(conn); drmModeFreeResources(res); close(fd);
    logmsg("=== done ===\n");
    return 0;
}
