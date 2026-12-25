# oldPrefsView.cpp is commented out of the makefile and is not in this build.
kanso_port_program(Butterfly
	PACKAGE_DATA deepswirl.png
    PACKAGE_SECTION demos
    PACKAGE_CATEGORY Graphics-Design
)
# Deskbar package link: kits this port calls.
if(TARGET Butterfly)
	target_link_libraries(Butterfly PRIVATE kanso_tracker_so kanso_translation_so)
endif()
