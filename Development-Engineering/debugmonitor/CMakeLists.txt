# Scribble is a separate sample and DebugClient is a static library.
# The upstream app Makefile lists main.cpp, Tracer.cpp, and DebugMonitor.cpp.
kanso_port_program(DebugMonitor
    PACKAGE_SECTION development
    PACKAGE_CATEGORY Development-Engineering
)
