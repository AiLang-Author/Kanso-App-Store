kanso_port_program(ThemeManager
    PACKAGE_SECTION preferences
    PACKAGE_CATEGORY Desktop-Input
    LIBS kanso_translation_so kanso_media kanso_textencoding
    PACKAGE_MENU "Theme Manager"
    # The theme add-ons are built into the program.
    DEFINES SINGLE_BINARY
    # Not in the original makefile.
    EXCLUDE PulseAddon.cpp
)
target_include_directories(kanso_port_ThemeManager PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/src)
if(TARGET ThemeManager)
	target_include_directories(ThemeManager PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src)
endif()
