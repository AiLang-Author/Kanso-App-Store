kanso_port_program(FlyingTroll
	PACKAGE_DATA images
    PACKAGE_SECTION development
    PACKAGE_CATEGORY Development-Engineering
)
# Deskbar package link: kits this port calls.
if(TARGET FlyingTroll)
	target_link_libraries(FlyingTroll PRIVATE kanso_tracker_so kanso_translation_so)
endif()
