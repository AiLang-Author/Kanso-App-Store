/* The mule Qt plugin compiles isOpenGLEnabled() to return false, so
   QOpenGLWidget never gets a context and the navigation cube crashes.
   This is loaded only with FreeCAD. It also drops BGL_SHARE_CONTEXT,
   which faults context creation. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>

int _ZN17QHaikuIntegration15isOpenGLEnabledEv(void *self)
{
    (void)self;
    return 1;
}

typedef void (*bgl_fn)(void *, const void *, const char *,
                       unsigned long, unsigned long, unsigned long);

static void bgl_call(const char *symbol, void *self, const void *rect,
                     const char *name, unsigned long resize,
                     unsigned long mode, unsigned long options)
{
    static bgl_fn real_c1;
    static bgl_fn real_c2;
    bgl_fn real;
    unsigned long keep = options & ~(unsigned long)0x4c9;

    if (symbol[12] == '1') {
        if (!real_c1)
            real_c1 = (bgl_fn)dlsym(RTLD_NEXT, symbol);
        real = real_c1;
    } else {
        if (!real_c2)
            real_c2 = (bgl_fn)dlsym(RTLD_NEXT, symbol);
        real = real_c2;
    }
    if (keep != options)
        fprintf(stderr, "fcgl-on: BGLView options %#lx -> %#lx\n", options, keep);
    if (real)
        real(self, rect, name, resize, mode, keep);
}

void _ZN7BGLViewC1E5BRectPKcmmm(void *self, const void *rect, const char *name,
                                unsigned long resize, unsigned long mode,
                                unsigned long options)
{
    bgl_call("_ZN7BGLViewC1E5BRectPKcmmm", self, rect, name, resize, mode, options);
}

void _ZN7BGLViewC2E5BRectPKcmmm(void *self, const void *rect, const char *name,
                                unsigned long resize, unsigned long mode,
                                unsigned long options)
{
    bgl_call("_ZN7BGLViewC2E5BRectPKcmmm", self, rect, name, resize, mode, options);
}
