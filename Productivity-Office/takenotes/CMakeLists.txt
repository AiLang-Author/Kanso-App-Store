kanso_port_program(TakeNotes
    PACKAGE_SECTION productivity
    PACKAGE_CATEGORY Productivity-Office
    LIBS kanso_tracker_so
    PACKAGE_MENU "Take Notes"
    # Its header is not in the original archive.
    EXCLUDE SettingsWindow.cpp
)
