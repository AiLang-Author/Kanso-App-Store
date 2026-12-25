kanso_port_program(Dockbert
	PACKAGE_SECTION applets
	PACKAGE_CATEGORY Desktop-Input
	OUTPUT_NAME Dockbert
)
# Deskbar package link: kits this port calls.
if(TARGET Dockbert)
	target_link_libraries(Dockbert PRIVATE kanso_tracker_so)
endif()
