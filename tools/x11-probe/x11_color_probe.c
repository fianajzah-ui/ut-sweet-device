#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv) {
    int r=255,g=128,b=0; /* orange */
    int w=400,h=400, hold=10;
    if (argc>1) r=atoi(argv[1]);
    if (argc>2) g=atoi(argv[2]);
    if (argc>3) b=atoi(argv[3]);
    if (argc>4) hold=atoi(argv[4]);
    if (argc>5) w=atoi(argv[5]);
    if (argc>6) h=atoi(argv[6]);
    fprintf(stderr, "[XPROBE] start color=(%d,%d,%d) hold=%ds size=%dx%d\n", r,g,b,hold,w,h);
    const char *dispname = getenv("DISPLAY");
    fprintf(stderr, "[XPROBE] DISPLAY=%s\n", dispname?dispname:"(null)");
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "[XPROBE] XOpenDisplay failed\n"); return 2; }
    int screen = DefaultScreen(dpy);
    Window root = RootWindow(dpy, screen);
    unsigned long pixel = ((r & 0xff) << 16) | ((g & 0xff) << 8) | (b & 0xff);
    XSetWindowAttributes attrs;
    attrs.background_pixel = pixel;
    attrs.event_mask = ExposureMask | StructureNotifyMask;
    Window win = XCreateWindow(dpy, root, 50, 50, w, h, 0,
        CopyFromParent, InputOutput, CopyFromParent,
        CWBackPixel | CWEventMask, &attrs);
    XStoreName(dpy, win, "x11-color-probe");
    XMapWindow(dpy, win);
    XFlush(dpy);
    fprintf(stderr, "[XPROBE] window mapped id=0x%lx pixel=0x%lx\n", (unsigned long)win, pixel);
    /* paint manually too */
    GC gc = XCreateGC(dpy, win, 0, NULL);
    XSetForeground(dpy, gc, pixel);
    for (int i=0;i<hold;i++) {
        while (XPending(dpy)) { XEvent ev; XNextEvent(dpy, &ev); }
        XFillRectangle(dpy, win, gc, 0, 0, w, h);
        XFlush(dpy);
        if (i==0) fprintf(stderr, "[XPROBE] first fill+flush done\n");
        sleep(1);
        fprintf(stderr, "[XPROBE] holding... %d/%d\n", i+1, hold);
    }
    fprintf(stderr, "[XPROBE] done\n");
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    return 0;
}
