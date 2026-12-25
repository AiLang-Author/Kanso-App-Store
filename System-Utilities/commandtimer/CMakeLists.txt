kanso_port_program(CommandTimer
    PACKAGE_SECTION utilities
    PACKAGE_CATEGORY System-Utilities
)
# Deskbar package link: kits this port calls.
if(TARGET CommandTimer)
	target_link_libraries(CommandTimer PRIVATE kanso_tracker_so)
endif()
