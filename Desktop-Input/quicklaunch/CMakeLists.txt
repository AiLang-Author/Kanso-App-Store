kanso_port_program(QuickLaunch
    PACKAGE_SECTION utilities
    PACKAGE_CATEGORY Desktop-Input
)
# Deskbar package link: kits this port calls.
if(TARGET QuickLaunch)
	target_link_libraries(QuickLaunch PRIVATE kanso_tracker_so)
endif()
