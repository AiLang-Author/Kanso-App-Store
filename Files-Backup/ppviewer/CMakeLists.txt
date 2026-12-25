# ppcrack.c is a separate program. The upstream Makefile lists
# AboutWindow.cpp, MainWindow.cpp, and app.cpp.
kanso_port_program(PPViewer
    PACKAGE_SECTION utilities
    PACKAGE_CATEGORY Files-Backup
    OUTPUT_NAME ppviewer
)
if(TARGET PPViewer)
	target_link_libraries(PPViewer PRIVATE kanso_tracker_so)
endif()
