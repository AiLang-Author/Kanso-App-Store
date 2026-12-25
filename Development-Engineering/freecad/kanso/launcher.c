#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
int main(int argc, char **argv) {
    (void)argc;
    setenv("HOME", "/users/admin", 1);
    setenv("USER", "admin", 1);
    setenv("LOGNAME", "admin", 1);
    setenv("XDG_CONFIG_HOME", "/users/admin/.config", 1);
    setenv("XDG_CACHE_HOME", "/users/admin/.cache", 1);
    setenv("XDG_RUNTIME_DIR", "/tmp", 1);
    setenv("QT_QPA_PLATFORM", "haiku", 1);
    setenv("QT_PLUGIN_PATH",
           "/usr/local/freecad/plugins:/usr/lib/kanso/lib/qt6-base/plugins", 1);
    setenv("QT_QPA_PLATFORM_PLUGIN_PATH", "/usr/local/freecad/plugins/platforms", 1);
    setenv("LD_LIBRARY_PATH",
           "/usr/lib/kanso/lib/qt6-base/lib:/usr/lib/kanso/lib/qt6-svg/lib:"
           "/usr/local/freecad/lib:/usr/local/freecad/extra", 1);
    setenv("LD_PRELOAD", "/usr/local/freecad/extra/libfcgl.so", 1);
    setenv("QT_WIDGETS_RHI", "0", 1);
    /* Isolated Python config ignores PYTHONUTF8. The filesystem encoding is
       whatever setlocale(LC_ALL, "") picked up. This guest has C.UTF-8. */
    setenv("LANG", "C.UTF-8", 1);
    setenv("LC_ALL", "C.UTF-8", 1);
    if (chdir("/users/admin/FreeCAD") != 0)
        perror("chdir");
    argv[0] = "/usr/local/freecad/bin/FreeCAD";
    execv(argv[0], argv);
    perror("exec FreeCAD");
    return 127;
}
