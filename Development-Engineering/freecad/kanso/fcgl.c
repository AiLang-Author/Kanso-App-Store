#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

typedef void *fc_egl_obj;
typedef int fc_eglint;
typedef fc_egl_obj (*fc_create_fn)(fc_egl_obj, fc_egl_obj, fc_egl_obj, const fc_eglint *);
typedef void (*fc_setver_fn)(void *, int);

/* libqhaiku rewrites an unspecified format to OpenGL 2.1. The real context
   is 4.5, and Qt bakes the compositor shader from the format it was told. */
static fc_setver_fn real_major;
static fc_setver_fn real_minor;
static __thread int pending_major = -1;

static void resolve_format(void)
{
    if (!real_major) {
        real_major = (fc_setver_fn)dlsym(RTLD_NEXT, "_ZN14QSurfaceFormat15setMajorVersionEi");
        real_minor = (fc_setver_fn)dlsym(RTLD_NEXT, "_ZN14QSurfaceFormat15setMinorVersionEi");
    }
}

void _ZN14QSurfaceFormat15setMajorVersionEi(void *self, int version)
{
    resolve_format();
    pending_major = version;
    real_major(self, version);
}

void _ZN14QSurfaceFormat15setMinorVersionEi(void *self, int version)
{
    resolve_format();
    if (pending_major == 2 && version == 1) {
        fprintf(stderr, "fcgl: QSurfaceFormat 2.1 -> 4.5\n");
        real_major(self, 4);
        real_minor(self, 5);
    } else {
        real_minor(self, version);
    }
    pending_major = -1;
}

/* QOpenGLWidget forces rhiFlush. The Haiku flush then clips away every
   OpenGL child, so a full-window child leaves the panel color showing.
   After the software flush, blit the whole raster bitmap with no clip. */
static unsigned char *fc_cap;
static int fc_cap_w;
static int fc_cap_h;
static size_t fc_cap_bytes;
static __thread int fc_in_capture;

/* Draw counters tell a flat read apart from a frame that never drew.
   Coin and Qt resolve many of these through GetGLProcAddress, so the
   wrappers are also returned from that hook. */
static int fc_draws;
static int fc_clears;
static int fc_binds;

typedef void (*fc_drawarr_fn)(unsigned int, int, int);
typedef void (*fc_drawelem_fn)(unsigned int, int, unsigned int, const void *);
typedef void (*fc_clear_fn)(unsigned int);
typedef void (*fc_bindfb_fn)(unsigned int, unsigned int);
static fc_drawarr_fn real_drawarr;
static fc_drawelem_fn real_drawelem;
static fc_clear_fn real_clear;
static fc_bindfb_fn real_bindfb;

static void resolve_draw(void)
{
    if (!real_drawarr)
        real_drawarr = (fc_drawarr_fn)dlsym(RTLD_NEXT, "glDrawArrays");
    if (!real_drawelem)
        real_drawelem = (fc_drawelem_fn)dlsym(RTLD_NEXT, "glDrawElements");
    if (!real_clear)
        real_clear = (fc_clear_fn)dlsym(RTLD_NEXT, "glClear");
    if (!real_bindfb)
        real_bindfb = (fc_bindfb_fn)dlsym(RTLD_NEXT, "glBindFramebuffer");
}


void glDrawArrays(unsigned int mode, int first, int count)
{
    resolve_draw();
    fc_draws++;
    if (real_drawarr)
        real_drawarr(mode, first, count);
}

void glDrawElements(unsigned int mode, int count, unsigned int type, const void *indices)
{
    resolve_draw();
    fc_draws++;
    if (real_drawelem)
        real_drawelem(mode, count, type, indices);
}

void glClear(unsigned int mask)
{
    resolve_draw();
    if (mask & 0x4000u)
        fc_clears++;
    if (real_clear)
        real_clear(mask);
}

/* Read one framebuffer of the current context into fc_cap. Returns 1 when
   fc_cap holds that frame. */
static int fc_snarf(int which)
{
    typedef void (*getiv_fn)(unsigned int, int *);
    typedef void (*read_fn)(int, int, int, int, unsigned int, unsigned int, void *);
    typedef void (*store_fn)(unsigned int, int);
    typedef void (*readbuf_fn)(unsigned int);
    typedef unsigned int (*err_fn)(void);
    typedef void (*getfb_fn)(unsigned int, unsigned int, unsigned int, int *);
    typedef void (*gentex_fn)(int, unsigned int *);
    typedef void (*bindtex_fn)(unsigned int, unsigned int);
    typedef void (*teximage_fn)(unsigned int, int, int, int, int, int, unsigned int, unsigned int, const void *);
    typedef void (*texparam_fn)(unsigned int, unsigned int, int);
    typedef void (*fbtex_fn)(unsigned int, unsigned int, unsigned int, unsigned int, int);
    typedef void (*blit_fn)(int, int, int, int, int, int, int, int, unsigned int, unsigned int);
    typedef void (*bindrb_fn)(unsigned int, unsigned int);
    typedef void (*getrb_fn)(unsigned int, unsigned int, int *);
    typedef void (*gettex_fn)(unsigned int, int, unsigned int, int *);
    static getiv_fn getiv;
    static read_fn readpix;
    static store_fn pixstore;
    static readbuf_fn readbuf;
    static err_fn geterr;
    static getfb_fn getfb;
    static gentex_fn gen_tex;
    static gentex_fn gen_fbo;
    static bindtex_fn bind_tex;
    static teximage_fn tex_image;
    static texparam_fn tex_param;
    static fbtex_fn fb_tex;
    static blit_fn blit_fb;
    static bindrb_fn bind_rb;
    static getrb_fn get_rb;
    static gettex_fn get_tex;
    static unsigned char *scratch;
    static size_t scratch_bytes;
    static unsigned int resolve_fbo;
    static unsigned int resolve_tex;
    static int resolve_w;
    static int resolve_h;
    static int logs;
    static int ppm_done;
    int draw_fbo = 0;
    int read_fbo = 0;
    int read_buffer = 0;
    int draw_buffer = 0;
    int pack_align = 4;
    int pack_row = 0;
    int pack_skip_rows = 0;
    int pack_skip_pixels = 0;
    int tex_binding = 0;
    int vp[4];
    int w = 0;
    int h = 0;
    int att_type = 0;
    int att_name = 0;
    size_t bytes;
    size_t i;
    unsigned int err = 0;
    unsigned lo = 0;
    unsigned hi = 0;
    int vary = 0;
    int kept = 0;

    if (fc_in_capture)
        return 0;
    fc_in_capture = 1;
    resolve_draw();
    if (!getiv) {
        getiv = (getiv_fn)dlsym(RTLD_NEXT, "glGetIntegerv");
        readpix = (read_fn)dlsym(RTLD_NEXT, "glReadPixels");
        pixstore = (store_fn)dlsym(RTLD_NEXT, "glPixelStorei");
        readbuf = (readbuf_fn)dlsym(RTLD_NEXT, "glReadBuffer");
        geterr = (err_fn)dlsym(RTLD_NEXT, "glGetError");
        getfb = (getfb_fn)dlsym(RTLD_NEXT, "glGetFramebufferAttachmentParameteriv");
        gen_tex = (gentex_fn)dlsym(RTLD_NEXT, "glGenTextures");
        gen_fbo = (gentex_fn)dlsym(RTLD_NEXT, "glGenFramebuffers");
        bind_tex = (bindtex_fn)dlsym(RTLD_NEXT, "glBindTexture");
        tex_image = (teximage_fn)dlsym(RTLD_NEXT, "glTexImage2D");
        tex_param = (texparam_fn)dlsym(RTLD_NEXT, "glTexParameteri");
        fb_tex = (fbtex_fn)dlsym(RTLD_NEXT, "glFramebufferTexture2D");
        blit_fb = (blit_fn)dlsym(RTLD_NEXT, "glBlitFramebuffer");
        bind_rb = (bindrb_fn)dlsym(RTLD_NEXT, "glBindRenderbuffer");
        get_rb = (getrb_fn)dlsym(RTLD_NEXT, "glGetRenderbufferParameteriv");
        get_tex = (gettex_fn)dlsym(RTLD_NEXT, "glGetTexLevelParameteriv");
    }
    if (!getiv || !readpix || !pixstore || !real_bindfb) {
        fc_in_capture = 0;
        return 0;
    }
    while (geterr && geterr() != 0) {
    }
    getiv(0x8CA6, &draw_fbo);
    getiv(0x8CAA, &read_fbo);
    getiv(0x0C02, &read_buffer);
    getiv(0x0C01, &draw_buffer);
    getiv(0x0D05, &pack_align);
    getiv(0x0D02, &pack_row);
    getiv(0x0D03, &pack_skip_rows);
    getiv(0x0D04, &pack_skip_pixels);
    getiv(0x8069, &tex_binding);
    getiv(0x0BA2, vp);
    while (geterr && geterr() != 0) {
    }
    if (which < 0)
        which = draw_fbo;
    w = vp[2];
    h = vp[3];
    real_bindfb(0x8CA8, (unsigned int)which);
    if (which == 0) {
        if (readbuf)
            readbuf(0x0405); /* GL_BACK */
    } else if (readbuf) {
        readbuf(0x8CE0); /* GL_COLOR_ATTACHMENT0 */
    }
    if (getfb && which != 0) {
        att_type = 0;
        att_name = 0;
        getfb(0x8CA8, 0x8CE0, 0x8CD0, &att_type);
        getfb(0x8CA8, 0x8CE0, 0x8CD1, &att_name);
        while (geterr && geterr() != 0) {
        }
        if (att_type == 0x1702 && get_tex && bind_tex && att_name) {
            int tw = 0;
            int th = 0;
            bind_tex(0x0DE1, (unsigned int)att_name);
            get_tex(0x0DE1, 0, 0x1000, &tw);
            get_tex(0x0DE1, 0, 0x1001, &th);
            bind_tex(0x0DE1, (unsigned int)tex_binding);
            while (geterr && geterr() != 0) {
            }
            if (tw >= 80 && th >= 80 && tw <= 4096 && th <= 4096) {
                w = tw;
                h = th;
            }
        } else if (att_type == 0x8D41 && get_rb && bind_rb && att_name) {
            int tw = 0;
            int th = 0;
            int prev_rb = 0;
            getiv(0x8CA7, &prev_rb);
            bind_rb(0x8D41, (unsigned int)att_name);
            get_rb(0x8D41, 0x8D42, &tw);
            get_rb(0x8D41, 0x8D43, &th);
            bind_rb(0x8D41, (unsigned int)prev_rb);
            while (geterr && geterr() != 0) {
            }
            if (tw >= 80 && th >= 80 && tw <= 4096 && th <= 4096) {
                w = tw;
                h = th;
            }
        }
    }
    if (w < 80 || h < 80 || w > 4096 || h > 4096)
        goto restore;
    bytes = (size_t)w * (size_t)h * 4;
    if (bytes > scratch_bytes) {
        unsigned char *next = (unsigned char *)realloc(scratch, bytes);
        if (!next)
            goto restore;
        scratch = next;
        scratch_bytes = bytes;
    }
    pixstore(0x0D05, 1);
    pixstore(0x0D02, 0);
    pixstore(0x0D03, 0);
    pixstore(0x0D04, 0);
    readpix(0, 0, w, h, 0x80E1, 0x1401, scratch);
    err = geterr ? geterr() : 0;
    if (err != 0 && blit_fb && gen_tex && gen_fbo && bind_tex && tex_image && tex_param && fb_tex) {
        while (geterr && geterr() != 0) {
        }
        if (!resolve_fbo || resolve_w != w || resolve_h != h) {
            if (!resolve_tex)
                gen_tex(1, &resolve_tex);
            if (!resolve_fbo)
                gen_fbo(1, &resolve_fbo);
            bind_tex(0x0DE1, resolve_tex);
            tex_image(0x0DE1, 0, 0x8058, w, h, 0, 0x1908, 0x1401, NULL);
            tex_param(0x0DE1, 0x2801, 0x2600);
            tex_param(0x0DE1, 0x2800, 0x2600);
            real_bindfb(0x8CA9, resolve_fbo);
            fb_tex(0x8CA9, 0x8CE0, 0x0DE1, resolve_tex, 0);
            bind_tex(0x0DE1, (unsigned int)tex_binding);
            resolve_w = w;
            resolve_h = h;
        }
        real_bindfb(0x8CA8, (unsigned int)which);
        real_bindfb(0x8CA9, resolve_fbo);
        if (which == 0 && readbuf)
            readbuf(0x0405);
        else if (readbuf)
            readbuf(0x8CE0);
        blit_fb(0, 0, w, h, 0, 0, w, h, 0x4000, 0x2600);
        real_bindfb(0x8CA8, resolve_fbo);
        if (readbuf)
            readbuf(0x8CE0);
        while (geterr && geterr() != 0) {
        }
        readpix(0, 0, w, h, 0x80E1, 0x1401, scratch);
        err = geterr ? geterr() : 0;
        if (err == 0 && logs < 8)
            fprintf(stderr, "fcgl: resolved msaa fbo %d %dx%d\n", which, w, h);
    }
    if (err != 0) {
        if (logs < 8)
            fprintf(stderr, "fcgl: fbo read failed 0x%x fbo %d %dx%d att %d name %d drawbuf 0x%x\n",
                    err, which, w, h, att_type, att_name, draw_buffer);
        logs++;
        goto restore;
    }
    lo = (unsigned)scratch[0] | ((unsigned)scratch[1] << 8) | ((unsigned)scratch[2] << 16);
    hi = lo;
    for (i = 4; i < bytes; i += 16) {
        unsigned c = (unsigned)scratch[i] | ((unsigned)scratch[i + 1] << 8) | ((unsigned)scratch[i + 2] << 16);
        if (c < lo)
            lo = c;
        if (c > hi)
            hi = c;
    }
    vary = lo != hi;
    if (bytes > fc_cap_bytes) {
        unsigned char *next = (unsigned char *)realloc(fc_cap, bytes);
        if (!next)
            goto restore;
        fc_cap = next;
        fc_cap_bytes = bytes;
    }
    memcpy(fc_cap, scratch, bytes);
    fc_cap_w = w;
    fc_cap_h = h;
    kept = 1;
    if (logs < 10) {
        fprintf(stderr,
                "fcgl: snarf fbo %d %dx%d vary %d color %06x..%06x att %d/%d drawbuf 0x%x draws %d kept %d\n",
                which, w, h, vary, lo, hi, att_type, att_name, draw_buffer, fc_draws, kept);
        logs++;
    }
    if (vary && !ppm_done && w >= 400) {
        FILE *ppm = fopen("/tmp/fc-fbo.ppm", "wb");
        if (ppm) {
            int y;
            fprintf(ppm, "P6\n%d %d\n255\n", w, h);
            for (y = h - 1; y >= 0; y--) {
                int x;
                const unsigned char *row = scratch + (size_t)y * (size_t)w * 4;
                for (x = 0; x < w; x++) {
                    unsigned char rgb[3];
                    rgb[0] = row[x * 4 + 2];
                    rgb[1] = row[x * 4 + 1];
                    rgb[2] = row[x * 4 + 0];
                    fwrite(rgb, 1, 3, ppm);
                }
            }
            fclose(ppm);
            ppm_done = 1;
            fprintf(stderr, "fcgl: wrote /tmp/fc-fbo.ppm\n");
        }
    }
restore:
    pixstore(0x0D05, pack_align);
    pixstore(0x0D02, pack_row);
    pixstore(0x0D03, pack_skip_rows);
    pixstore(0x0D04, pack_skip_pixels);
    if (bind_tex)
        bind_tex(0x0DE1, (unsigned int)tex_binding);
    real_bindfb(0x8CA9, (unsigned int)draw_fbo);
    real_bindfb(0x8CA8, (unsigned int)read_fbo);
    if (readbuf)
        readbuf((unsigned int)read_buffer);
    while (geterr && geterr() != 0) {
    }
    fc_in_capture = 0;
    return kept;
}

void glBindFramebuffer(unsigned int target, unsigned int fbo)
{
    resolve_draw();
    fc_binds++;
    if (real_bindfb)
        real_bindfb(target, fbo);
}

/* Qt hands rhiFlush the list of QOpenGLWidgets in this window. Copy each
   view's own framebuffer into the raster store where that view shows.
   Guessing the frame from GL traffic pasted an old picture of the model
   over the Start page, which then took the clicks.

   Qt fills the area of a QOpenGLWidget with transparent, so a hole is a
   pixel with alpha 0. Painted pixels, black ones too, have alpha 255.
   That covers the Start page and the see-through task panel, which are
   stacked on top of a view that is still in the list. The copied pixels
   keep alpha 0, so the hole is still marked for the next frame. */
typedef struct { long lo, hi; } fc_qrect;

static void fc_composite(void *store, void *textures)
{
    typedef int (*count_fn)(const void *);
    typedef fc_qrect (*geom_fn)(const void *, int);
    typedef void *(*source_fn)(void *, int);
    typedef void (*widget_fn)(void *);
    typedef unsigned int (*fbo_fn)(const void *);
    typedef unsigned char (*valid_fn)(const void *);
    typedef unsigned long long (*sz_fn)(const void *);
    typedef unsigned char *(*bits_fn)(void *);
    typedef long (*bpl_fn)(const void *);
    static count_fn count;
    static geom_fn geometry;
    static source_fn source;
    static widget_fn make_current;
    static widget_fn done_current;
    static fbo_fn default_fbo;
    static valid_fn is_valid;
    static sz_fn img_size;
    static bits_fn img_bits;
    static bpl_fn img_bpl;
    static int state;
    void *image = (char *)store + 0x10;
    unsigned char *bits;
    unsigned long long sz;
    long bpl;
    int img_w, img_h, n, i;

    if (!textures)
        return;
    if (!state) {
        void *gui = dlopen("libQt6Gui.so.6", RTLD_LAZY | RTLD_NOLOAD);
        void *glw = dlopen("libQt6OpenGLWidgets.so.6", RTLD_LAZY | RTLD_NOLOAD);
        if (gui && glw) {
            count = (count_fn)dlsym(gui, "_ZNK20QPlatformTextureList5countEv");
            geometry = (geom_fn)dlsym(gui, "_ZNK20QPlatformTextureList8geometryEi");
            source = (source_fn)dlsym(gui, "_ZN20QPlatformTextureList6sourceEi");
            img_size = (sz_fn)dlsym(gui, "_ZNK6QImage4sizeEv");
            img_bits = (bits_fn)dlsym(gui, "_ZNK6QImage9constBitsEv");
            img_bpl = (bpl_fn)dlsym(gui, "_ZNK6QImage12bytesPerLineEv");
            make_current = (widget_fn)dlsym(glw, "_ZN13QOpenGLWidget11makeCurrentEv");
            done_current = (widget_fn)dlsym(glw, "_ZN13QOpenGLWidget11doneCurrentEv");
            default_fbo = (fbo_fn)dlsym(glw, "_ZNK13QOpenGLWidget24defaultFramebufferObjectEv");
            is_valid = (valid_fn)dlsym(glw, "_ZNK13QOpenGLWidget7isValidEv");
        }
        state = count && geometry && source && img_size && img_bits && img_bpl
            && make_current && done_current && default_fbo && is_valid ? 1 : -1;
        fprintf(stderr, "fcgl: view compositor %s\n", state > 0 ? "ready" : "symbols missing");
    }
    if (state < 0)
        return;
    sz = img_size(image);
    img_w = (int)sz;
    img_h = (int)(sz >> 32);
    bits = img_bits(image);
    bpl = img_bpl(image);
    if (!bits || bpl < (long)img_w * 4)
        return;
    n = count(textures);
    for (i = 0; i < n; i++) {
        void *w = source(textures, i);
        fc_qrect g;
        int gx, gy, x, y, ok;

        if (!w || !is_valid(w))
            continue;
        make_current(w);
        ok = fc_snarf((int)default_fbo(w));
        done_current(w);
        if (!ok)
            continue;
        g = geometry(textures, i);
        gx = (int)g.lo;
        gy = (int)(g.lo >> 32);
        for (y = gy < 0 ? -gy : 0; y < fc_cap_h && gy + y < img_h; y++) {
            unsigned int *dst = (unsigned int *)(void *)(bits + (long)(gy + y) * bpl) + gx;
            const unsigned int *src = (const unsigned int *)(void *)fc_cap
                + (size_t)(fc_cap_h - 1 - y) * (size_t)fc_cap_w;
            for (x = gx < 0 ? -gx : 0; x < fc_cap_w && gx + x < img_w; x++) {
                if ((dst[x] >> 24) == 0)
                    dst[x] = src[x] & 0xffffffu;
            }
        }
    }
}

static void fc_present_full(void *store, void *window, int log_slot)
{
    typedef unsigned long long (*sz_fn)(void *);
    typedef const unsigned char *(*bits_fn)(const void *);
    typedef long (*bpl_fn)(const void *);
    typedef int (*fmt_fn)(const void *);
    typedef unsigned long long (*winid_fn)(void *);
    typedef void *(*view_fn)(unsigned long long);
    typedef int (*lock_fn)(void *, long);
    typedef void (*mode_fn)(void *, int);
    typedef void (*clip_fn)(void *, void *);
    typedef void (*draw_fn)(void *, const void *, const float *, const float *);
    typedef void (*sync_fn)(const void *);
    typedef void (*unlock_fn)(void *);
    static sz_fn img_size;
    static bits_fn img_bits;
    static bpl_fn img_bpl;
    static fmt_fn img_fmt;
    static winid_fn win_id;
    static view_fn view_for;
    static lock_fn lock_looper;
    static mode_fn set_mode;
    static clip_fn set_clip;
    static draw_fn draw_bmp;
    static sync_fn view_sync;
    static unlock_fn unlock_looper;
    static int dumped;
    void *image;
    void *bitmap;
    void *view;
    void *bview;
    unsigned long long sz;
    unsigned long long id;
    int w;
    int h;
    int lock;
    const unsigned char *bits;
    long bpl;
    float rect[4];

    if (!img_size) {
        void *gui = dlopen("libQt6Gui.so.6", RTLD_LAZY | RTLD_NOLOAD);
        void *plugin = dlopen("/usr/local/freecad/plugins/platforms/libqhaiku.so", RTLD_LAZY | RTLD_NOLOAD);
        void *be = dlopen("/usr/lib/libbe.so", RTLD_LAZY | RTLD_NOLOAD);
        if (!gui)
            gui = dlopen("libQt6Gui.so.6", RTLD_LAZY);
        if (!plugin)
            plugin = dlopen("libqhaiku.so", RTLD_LAZY | RTLD_NOLOAD);
        if (!be)
            be = dlopen("/usr/lib/libbe.so", RTLD_LAZY | RTLD_GLOBAL);
        img_size = (sz_fn)dlsym(gui ? gui : RTLD_DEFAULT, "_ZNK6QImage4sizeEv");
        img_bits = (bits_fn)dlsym(gui ? gui : RTLD_DEFAULT, "_ZNK6QImage9constBitsEv");
        img_bpl = (bpl_fn)dlsym(gui ? gui : RTLD_DEFAULT, "_ZNK6QImage12bytesPerLineEv");
        img_fmt = (fmt_fn)dlsym(gui ? gui : RTLD_DEFAULT, "_ZNK6QImage6formatEv");
        win_id = (winid_fn)dlsym(gui ? gui : RTLD_DEFAULT, "_ZNK7QWindow5winIdEv");
        view_for = (view_fn)dlsym(plugin ? plugin : RTLD_DEFAULT, "_ZN12QHaikuWindow12viewForWinIdEy");
        lock_looper = (lock_fn)dlsym(be ? be : RTLD_DEFAULT, "_ZN8BHandler21LockLooperWithTimeoutEl");
        set_mode = (mode_fn)dlsym(be ? be : RTLD_DEFAULT, "_ZN5BView14SetDrawingModeE12drawing_mode");
        set_clip = (clip_fn)dlsym(be ? be : RTLD_DEFAULT, "_ZN5BView23ConstrainClippingRegionEP7BRegion");
        draw_bmp = (draw_fn)dlsym(be ? be : RTLD_DEFAULT, "_ZN5BView15DrawBitmapAsyncEPK7BBitmap5BRectS3_");
        view_sync = (sync_fn)dlsym(be ? be : RTLD_DEFAULT, "_ZNK5BView4SyncEv");
        unlock_looper = (unlock_fn)dlsym(be ? be : RTLD_DEFAULT, "_ZN8BHandler12UnlockLooperEv");
        fprintf(stderr, "fcgl: present syms gui %p be %p plugin %p size %p view %p lock %p draw %p\n",
            gui, be, plugin, (void *)img_size, (void *)view_for,
            (void *)lock_looper, (void *)draw_bmp);
    }
    if (!img_size || !win_id || !view_for || !lock_looper || !draw_bmp
        || !view_sync || !unlock_looper || !window)
        return;

    image = (char *)store + 0x10;
    bitmap = *(void **)((char *)store + 0x28);
    sz = img_size(image);
    w = (int)sz;
    h = (int)(sz >> 32);
    bits = img_bits ? img_bits(image) : NULL;
    bpl = img_bpl ? img_bpl(image) : 0;
    if (log_slot < 4) {
        int uniq = 0;
        int samples = 0;
        unsigned colors[8];
        int fmt = img_fmt ? img_fmt(image) : -1;
        if (bits && w > 0 && h > 0 && bpl >= w * 4) {
            int stepx = w / 48;
            int stepy = h / 48;
            int y;
            if (stepx < 1)
                stepx = 1;
            if (stepy < 1)
                stepy = 1;
            for (y = 0; y < h; y += stepy) {
                int x;
                for (x = 0; x < w; x += stepx) {
                    const unsigned char *p = bits + (long)y * bpl + (long)x * 4;
                    unsigned c = (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16);
                    int k;
                    int seen = 0;
                    samples++;
                    for (k = 0; k < uniq; k++) {
                        if (colors[k] == c) {
                            seen = 1;
                            break;
                        }
                    }
                    if (!seen && uniq < 8)
                        colors[uniq++] = c;
                }
            }
        }
        fprintf(stderr, "fcgl: image %dx%d fmt %d bitmap %p bits %p uniq %d/%d\n",
            w, h, fmt, bitmap, (const void *)bits, uniq, samples);
        if (uniq > 0)
            fprintf(stderr, "fcgl: colors %06x %06x %06x\n",
                colors[0], uniq > 1 ? colors[1] : colors[0],
                uniq > 2 ? colors[2] : colors[0]);
    }
    if (!dumped && bits && w >= 200 && h >= 100 && bpl >= w * 4) {
        FILE *fp = fopen("/tmp/fc-backing.ppm", "wb");
        if (fp) {
            int y;
            fprintf(fp, "P6\n%d %d\n255\n", w, h);
            for (y = 0; y < h; y++) {
                const unsigned char *row = bits + (long)y * bpl;
                int x;
                for (x = 0; x < w; x++) {
                    unsigned char rgb[3];
                    rgb[0] = row[x * 4 + 2];
                    rgb[1] = row[x * 4 + 1];
                    rgb[2] = row[x * 4 + 0];
                    if (fwrite(rgb, 1, 3, fp) != 3)
                        break;
                }
            }
            fclose(fp);
            dumped = 1;
            fprintf(stderr, "fcgl: wrote /tmp/fc-backing.ppm\n");
        }
    }
    if (!bitmap || w <= 1 || h <= 1)
        return;
    id = win_id(window);
    view = view_for(id);
    if (!view)
        return;
    bview = (char *)view + 0x10;
    lock = lock_looper(bview, 1000000);
    if (lock != 0) {
        if (log_slot < 4)
            fprintf(stderr, "fcgl: present lock %d\n", lock);
        return;
    }
    if (set_mode)
        set_mode(bview, 0);
    if (set_clip)
        set_clip(bview, NULL);
    rect[0] = 0.f;
    rect[1] = 0.f;
    rect[2] = (float)(w - 1);
    rect[3] = (float)(h - 1);
    draw_bmp(bview, bitmap, rect, rect);
    view_sync(bview);
    unlock_looper(bview);
    if (log_slot < 4)
        fprintf(stderr, "fcgl: present full %dx%d\n", w, h);
}

static int fc_rhi_redirect(void *self, void *window, double dpr, const void *region,
                           const void *offset, void *textures, int translucent,
                           double opacity)
{
    typedef void (*flush_fn)(void *, void *, const void *, const void *);
    typedef struct { long lo, hi; } ret128;
    typedef ret128 (*bounds_fn)(const void *);
    static flush_fn flush;
    static bounds_fn bounds;
    static int logs;

    (void)dpr;
    (void)translucent;
    (void)opacity;
    if (!flush)
        flush = (flush_fn)dlsym(RTLD_DEFAULT,
            "_ZN18QHaikuBackingStore5flushEP7QWindowRK7QRegionRK6QPoint");
    if (!bounds)
        bounds = (bounds_fn)dlsym(RTLD_DEFAULT, "_ZNK7QRegion12boundingRectEv");
    if (logs < 4 && bounds && region) {
        ret128 r = bounds(region);
        fprintf(stderr, "fcgl: region %d,%d %dx%d\n",
            (int)r.lo, (int)(r.lo >> 32), (int)r.hi, (int)(r.hi >> 32));
    }
    fc_composite(self, textures);
    if (flush)
        flush(self, window, region, offset);
    fc_present_full(self, window, logs);
    if (logs < 4)
        logs++;
    return 0;
}

static void patch_backing_store(void)
{
    static int done;
    void *plugin;
    void *gui;
    void **vt;
    void *target;
    int i;
    uintptr_t page;

    if (done)
        return;
    plugin = dlopen("/usr/local/freecad/plugins/platforms/libqhaiku.so", RTLD_NOLOAD | RTLD_LAZY);
    if (!plugin)
        plugin = dlopen("libqhaiku.so", RTLD_NOLOAD | RTLD_LAZY);
    gui = dlopen("libQt6Gui.so.6", RTLD_NOLOAD | RTLD_LAZY);
    if (!plugin || !gui)
        return;
    vt = (void **)dlsym(plugin, "_ZTV18QHaikuBackingStore");
    target = dlsym(gui, "_ZN21QPlatformBackingStore8rhiFlushEP7QWindowdRK7QRegionRK6QPointP20QPlatformTextureListbd");
    if (!vt || !target) {
        fprintf(stderr, "fcgl: backing store symbols missing\n");
        done = 1;
        return;
    }
    for (i = 2; i < 48; i++) {
        if (vt[i] != target)
            continue;
        page = (uintptr_t)&vt[i] & ~(uintptr_t)4095;
        if (mprotect((void *)page, 8192, PROT_READ | PROT_WRITE) != 0) {
            fprintf(stderr, "fcgl: mprotect vtable failed\n");
            done = 1;
            return;
        }
        vt[i] = (void *)fc_rhi_redirect;
        mprotect((void *)page, 8192, PROT_READ);
        fprintf(stderr, "fcgl: patched rhiFlush slot %d\n", i);
        done = 1;
        return;
    }
    fprintf(stderr, "fcgl: rhiFlush slot not found\n");
    done = 1;
}

/* BGLView calls eglCreateContext with a null attrib list, which is an
   OpenGL 1.0 context. Qt's widget compositor needs uniform buffers, so
   ask Mesa for a 4.5 compatibility context when the caller did not. */
fc_egl_obj eglCreateContext(fc_egl_obj dpy, fc_egl_obj config,
                            fc_egl_obj share, const fc_eglint *attrib_list)
{
    static fc_create_fn real;
    static const fc_eglint gl45[] = {
        0x3098, 4,
        0x30FB, 5,
        0x30FD, 0x0002,
        0x3038
    };
    static const fc_eglint gl33[] = {
        0x3098, 3,
        0x30FB, 3,
        0x30FD, 0x0002,
        0x3038
    };
    fc_egl_obj ctx;

    patch_backing_store();
    if (!real)
        real = (fc_create_fn)dlsym(RTLD_NEXT, "eglCreateContext");
    if (attrib_list)
        return real(dpy, config, share, attrib_list);

    ctx = real(dpy, config, share, gl45);
    if (ctx) {
        fprintf(stderr, "fcgl: eglCreateContext 4.5 compatibility\n");
        return ctx;
    }
    ctx = real(dpy, config, share, gl33);
    if (ctx) {
        fprintf(stderr, "fcgl: eglCreateContext 3.3 compatibility\n");
        return ctx;
    }
    fprintf(stderr, "fcgl: eglCreateContext legacy\n");
    return real(dpy, config, share, attrib_list);
}

/* Kanso libGL rejects BGL_INDEX|BGL_ACCUM|BGL_OVERLAY|BGL_UNDERLAY|
   BGL_SHARE_CONTEXT (mask 0x4c9) and then stores no EGL context.
   Qt asks for BGL_SHARE_CONTEXT (0x400) on File → New. This libGL
   never passes a share handle to eglCreateContext, so clearing the
   bit still yields a real context. */
typedef void (*fc_bglctor_fn)(void *, const void *, const char *,
                              unsigned long, unsigned long, unsigned long);

static void bgl_ctor_call(const char *symbol, void *self, const void *rect,
                          const char *name, unsigned long resize,
                          unsigned long mode, unsigned long options)
{
    static fc_bglctor_fn real_c1;
    static fc_bglctor_fn real_c2;
    fc_bglctor_fn real;
    unsigned long keep = options & ~(unsigned long)0x4c9;

    if (symbol[12] == '1') {
        if (!real_c1)
            real_c1 = (fc_bglctor_fn)dlsym(RTLD_NEXT, symbol);
        real = real_c1;
    } else {
        if (!real_c2)
            real_c2 = (fc_bglctor_fn)dlsym(RTLD_NEXT, symbol);
        real = real_c2;
    }
    if (keep != options)
        fprintf(stderr, "fcgl: BGLView options %#lx -> %#lx\n", options, keep);
    if (real)
        real(self, rect, name, resize, mode, keep);
}

void _ZN7BGLViewC1E5BRectPKcmmm(void *self, const void *rect, const char *name,
                                unsigned long resize, unsigned long mode,
                                unsigned long options)
{
    bgl_ctor_call("_ZN7BGLViewC1E5BRectPKcmmm", self, rect, name, resize, mode, options);
}

void _ZN7BGLViewC2E5BRectPKcmmm(void *self, const void *rect, const char *name,
                                unsigned long resize, unsigned long mode,
                                unsigned long options)
{
    bgl_ctor_call("_ZN7BGLViewC2E5BRectPKcmmm", self, rect, name, resize, mode, options);
}

typedef unsigned int fc_gluint;
typedef int fc_glint;
typedef int fc_glsizei;
typedef char fc_glchar;
typedef unsigned char fc_glubyte;
typedef const fc_glubyte *(*fc_getstring_fn)(unsigned int);
typedef unsigned int (*fc_makecurrent_fn)(fc_egl_obj, fc_egl_obj, fc_egl_obj, fc_egl_obj);
typedef void (*fc_shadersource_fn)(fc_gluint, fc_glsizei, const fc_glchar *const *, const fc_glint *);
typedef void (*fc_compileshader_fn)(fc_gluint);
typedef void (*fc_getshaderiv_fn)(fc_gluint, fc_glint, fc_glint *);
typedef void (*fc_getinfolog_fn)(fc_gluint, fc_glsizei, fc_glsizei *, fc_glchar *);
typedef void (*fc_getsources_fn)(fc_gluint, fc_glsizei, fc_glsizei *, fc_glchar *);
typedef unsigned int (*fc_geterror_fn)(void);
typedef void *(*fc_getproc_fn)(void *, const char *);

typedef fc_gluint (*fc_createshader_fn)(fc_glint);
typedef fc_gluint (*fc_createprogram_fn)(void);

static fc_shadersource_fn real_source;
static fc_createprogram_fn real_createprog;
static fc_compileshader_fn real_compile;
static fc_createshader_fn real_create;
static fc_getshaderiv_fn real_getiv;
static fc_getinfolog_fn real_infolog;
static fc_getstring_fn real_getstring;
static fc_getproc_fn real_getproc;
static fc_makecurrent_fn real_make;
static fc_egl_obj cur_dpy, cur_draw, cur_read, cur_ctx;

static void restore_current(void)
{
    if (real_make && cur_ctx)
        real_make(cur_dpy, cur_draw, cur_read, cur_ctx);
}

typedef void (*fc_link_fn)(fc_gluint);
typedef void (*fc_getprogiv_fn)(fc_gluint, fc_glint, fc_glint *);

static fc_link_fn real_link;
static fc_getprogiv_fn real_getprogiv;
static fc_getinfolog_fn real_proglog;

void glShaderSource(fc_gluint shader, fc_glsizei count, const fc_glchar *const *string, const fc_glint *length)
{
    char *joined = NULL;
    char *rewritten = NULL;
    const fc_glchar *one = NULL;
    fc_glint one_len = 0;

    restore_current();
    if (count >= 1 && string && string[0]) {
        size_t total = 1;
        fc_glsizei i;
        for (i = 0; i < count; i++) {
            if (length && length[i] >= 0)
                total += (size_t)length[i];
            else if (string[i])
                total += strlen(string[i]);
        }
        joined = (char *)malloc(total);
        if (joined) {
            size_t at = 0;
            for (i = 0; i < count; i++) {
                size_t n;
                if (!string[i])
                    continue;
                n = (length && length[i] >= 0) ? (size_t)length[i] : strlen(string[i]);
                memcpy(joined + at, string[i], n);
                at += n;
            }
            joined[at] = 0;
        }
    }
    if (joined) {
        char *s = strstr(joined, "struct buf");
        char *u = strstr(joined, "uniform buf _17;");
        char *sw = s ? strstr(s, "textureSwizzle") : NULL;
        static const char good[] =
            "layout(std140) uniform buf\n{\n"
            "    mat4 vertexTransform;\n"
            "    mat3 textureTransform;\n"
            "    float opacity;\n"
            "    int textureSwizzle;\n} _17;";
        if (s && u && sw && s < sw && sw < u) {
            size_t head = (size_t)(s - joined);
            const char *tail = u + sizeof "uniform buf _17;" - 1;
            size_t tail_n = strlen(tail);
            rewritten = (char *)malloc(head + sizeof good + tail_n);
            if (rewritten) {
                memcpy(rewritten, joined, head);
                memcpy(rewritten + head, good, sizeof good - 1);
                memcpy(rewritten + head + sizeof good - 1, tail, tail_n + 1);
                if (strncmp(rewritten, "#version 150", 12) == 0) {
                    static const char nv[] = "#version 460 compatibility";
                    char *bumped = (char *)malloc(strlen(rewritten) + sizeof nv);
                    if (bumped) {
                        const char *rest = rewritten + 12;
                        memcpy(bumped, nv, sizeof nv - 1);
                        memcpy(bumped + sizeof nv - 1, rest, strlen(rest) + 1);
                        free(rewritten);
                        rewritten = bumped;
                    }
                }
                fprintf(stderr, "fcgl: rewrote compositor block\n");
                one = rewritten;
            }
        }
    }
    if (!real_source)
        fprintf(stderr, "fcgl: glShaderSource dropped, no proc\n");
    else if (one) {
        one_len = (fc_glint)strlen(one);
        real_source(shader, 1, &one, &one_len);
    } else
        real_source(shader, count, string, length);
    free(rewritten);
    free(joined);
}

void glLinkProgram(fc_gluint program)
{
    static int logs;
    fc_glint ok = 42;
    fc_glint n = 0;
    char buf[1500];

    restore_current();
    if (!real_link && real_getproc) {
        void *p = real_getproc(NULL, "glLinkProgram");
        if (p && p != (void *)glLinkProgram)
            real_link = (fc_link_fn)p;
    }
    if (!real_link)
        return;
    real_link(program);
    if (logs >= 3)
        return;
    buf[0] = 0;
    if (!real_getprogiv && real_getproc) {
        void *p = real_getproc(NULL, "glGetProgramiv");
        if (p)
            real_getprogiv = (fc_getprogiv_fn)p;
    }
    if (!real_proglog && real_getproc) {
        void *p = real_getproc(NULL, "glGetProgramInfoLog");
        if (p)
            real_proglog = (fc_getinfolog_fn)p;
    }
    if (real_getprogiv)
        real_getprogiv(program, 0x8B82, &ok);
    if (ok != 1 && real_getprogiv)
        real_getprogiv(program, 0x8B84, &n);
    if (ok != 1 && real_proglog && n > 1)
        real_proglog(program, (fc_glsizei)sizeof buf, NULL, buf);
    fprintf(stderr, "fcgl: link status %d program %u loglen %d log [%s]\n",
            ok, program, n, buf);
    logs++;
}


fc_gluint glCreateProgram(void)
{
    static int logs;
    fc_gluint id;

    restore_current();
    if (!real_createprog && real_getproc) {
        void *p = real_getproc(NULL, "glCreateProgram");
        if (p && p != (void *)glCreateProgram)
            real_createprog = (fc_createprogram_fn)p;
    }
    if (!real_createprog)
        return 0;
    id = real_createprog();
    if (logs < 4) {
        fprintf(stderr, "fcgl: glCreateProgram -> %u\n", id);
        logs++;
    }
    return id;
}

fc_gluint glCreateShader(fc_glint type)
{
    static int logs;
    fc_gluint id;

    restore_current();
    if (!real_create && real_getproc) {
        void *p = real_getproc(NULL, "glCreateShader");
        if (p && p != (void *)glCreateShader)
            real_create = (fc_createshader_fn)p;
    }
    if (!real_create)
        return 0;
    id = real_create(type);
    if (logs < 4) {
        fprintf(stderr, "fcgl: glCreateShader type 0x%x -> %u\n", type, id);
        logs++;
    }
    return id;
}

static __thread int in_getstring;

static const fc_glubyte *fc_gl_fallback(unsigned int name)
{
    switch (name) {
    case 0x1F00: return (const fc_glubyte *)"Kanso";
    case 0x1F01: return (const fc_glubyte *)"llvmpipe";
    case 0x1F02: return (const fc_glubyte *)"4.5 (Compatibility Profile) Mesa 24.0.0";
    case 0x8B8C: return (const fc_glubyte *)"4.50";
    default: return (const fc_glubyte *)"";
    }
}

const fc_glubyte *glGetString(unsigned int name)
{
    static int logs;
    const fc_glubyte *s = NULL;

    if (!real_getstring)
        real_getstring = (fc_getstring_fn)dlsym(RTLD_NEXT, "glGetString");
    if (in_getstring)
        return real_getstring ? real_getstring(name) : fc_gl_fallback(name);
    in_getstring = 1;
    if (real_getstring)
        s = real_getstring(name);
    if (!s && real_make && cur_ctx) {
        real_make(cur_dpy, cur_draw, cur_read, cur_ctx);
        if (real_getstring)
            s = real_getstring(name);
        if (logs < 4) {
            fprintf(stderr, "fcgl: glGetString 0x%x rebound -> %s\n",
                    name, s ? (const char *)s : "(null)");
            logs++;
        }
    }
    if (!s) {
        s = fc_gl_fallback(name);
        if (logs < 4) {
            fprintf(stderr, "fcgl: glGetString 0x%x fallback %s\n", name, (const char *)s);
            logs++;
        }
    }
    in_getstring = 0;
    return s;
}

void glCompileShader(fc_gluint shader)
{
    static int dumps;
    fc_glint ok = 0;
    fc_glint n = 0;
    char buf[1500];

    if (!real_compile)
        return;
    restore_current();
    if (!real_getstring && real_getproc) {
        void *p = real_getproc(NULL, "glGetString");
        if (p && p != (void *)glShaderSource)
            real_getstring = (fc_getstring_fn)p;
    }
    real_compile(shader);
    if (dumps >= 6 || !real_getiv)
        return;
    ok = 42;
    buf[0] = 0;
    real_getiv(shader, 0x8B81, &ok);
    {
        const fc_glubyte *ver = real_getstring ? real_getstring(0x1F02) : 0;
        if (ok == 1) {
            fprintf(stderr, "fcgl: compile ok shader %u ver %s\n",
                    shader, ver ? (const char *)ver : "(null)");
            dumps++;
            return;
        }
        if (real_getiv)
            real_getiv(shader, 0x8B84, &n);
        if (real_infolog && n > 1)
            real_infolog(shader, (fc_glsizei)sizeof buf, NULL, buf);
        fprintf(stderr, "fcgl: compile status %d shader %u ver %s loglen %d log [%s]\n",
                ok, shader, ver ? (const char *)ver : "(null)", n, buf);
        dumps++;
        return;
    }
}

void *_ZN7BGLView16GetGLProcAddressEPKc(void *self, const char *name)
{
    static fc_getproc_fn real;
    void *proc;
    if (!real)
        real = (fc_getproc_fn)dlsym(RTLD_NEXT, "_ZN7BGLView16GetGLProcAddressEPKc");
    real_getproc = real;
    proc = real(self, name);
    if (!name || !proc)
        return proc;
    if (strcmp(name, "glShaderSource") == 0 && proc != (void *)glShaderSource) {
        real_source = (fc_shadersource_fn)proc;
        return (void *)glShaderSource;
    }
    if (strcmp(name, "glCompileShader") == 0 && proc != (void *)glCompileShader) {
        real_compile = (fc_compileshader_fn)proc;
        return (void *)glCompileShader;
    }
    if (strcmp(name, "glCreateShader") == 0 && proc != (void *)glCreateShader) {
        real_create = (fc_createshader_fn)proc;
        return (void *)glCreateShader;
    }
    if (strcmp(name, "glCreateProgram") == 0 && proc != (void *)glCreateProgram) {
        real_createprog = (fc_createprogram_fn)proc;
        return (void *)glCreateProgram;
    }
    if (strcmp(name, "glLinkProgram") == 0 && proc != (void *)glLinkProgram) {
        real_link = (fc_link_fn)proc;
        return (void *)glLinkProgram;
    }
    if (strcmp(name, "glGetProgramiv") == 0)
        real_getprogiv = (fc_getprogiv_fn)proc;
    else if (strcmp(name, "glGetProgramInfoLog") == 0)
        real_proglog = (fc_getinfolog_fn)proc;
    if (strcmp(name, "glGetShaderiv") == 0)
        real_getiv = (fc_getshaderiv_fn)proc;
    else if (strcmp(name, "glGetShaderInfoLog") == 0)
        real_infolog = (fc_getinfolog_fn)proc;
    else if (strcmp(name, "glGetString") == 0 && proc != (void *)glGetString) {
        real_getstring = (fc_getstring_fn)proc;
        return (void *)glGetString;
    }
    else if (strcmp(name, "glDrawArrays") == 0 && proc != (void *)glDrawArrays) {
        real_drawarr = (fc_drawarr_fn)proc;
        return (void *)glDrawArrays;
    }
    else if (strcmp(name, "glDrawElements") == 0 && proc != (void *)glDrawElements) {
        real_drawelem = (fc_drawelem_fn)proc;
        return (void *)glDrawElements;
    }
    else if (strcmp(name, "glClear") == 0 && proc != (void *)glClear) {
        real_clear = (fc_clear_fn)proc;
        return (void *)glClear;
    }
    else if (strcmp(name, "glBindFramebuffer") == 0 && proc != (void *)glBindFramebuffer) {
        real_bindfb = (fc_bindfb_fn)proc;
        return (void *)glBindFramebuffer;
    }
    return proc;
}

unsigned int eglMakeCurrent(fc_egl_obj dpy, fc_egl_obj draw, fc_egl_obj read, fc_egl_obj ctx)
{
    static fc_makecurrent_fn real;
    static int reported;
    unsigned int ok;
    if (!real)
        real = (fc_makecurrent_fn)dlsym(RTLD_NEXT, "eglMakeCurrent");
    real_make = real;
    ok = real(dpy, draw, read, ctx);
    if (ok && ctx) {
        cur_dpy = dpy;
        cur_draw = draw;
        cur_read = read;
        cur_ctx = ctx;
    }
    if (ok && ctx && !reported) {
        fc_getstring_fn getstring = (fc_getstring_fn)dlsym(RTLD_DEFAULT, "glGetString");
        const fc_glubyte *ver = getstring ? getstring(0x1F02) : 0;
        const fc_glubyte *sl = getstring ? getstring(0x8B8C) : 0;
        fprintf(stderr, "fcgl: GL_VERSION %s\nfcgl: GLSL %s\n",
                ver ? (const char *)ver : "(null)",
                sl ? (const char *)sl : "(null)");
        reported = 1;
    }
    return ok;
}
