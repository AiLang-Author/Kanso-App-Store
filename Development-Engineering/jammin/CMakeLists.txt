kanso_port_program(JamMin
    PACKAGE_SECTION development
    PACKAGE_CATEGORY Development-Engineering
)
# Deskbar package link: kits this port calls.
if(TARGET JamMin)
	target_link_libraries(JamMin PRIVATE kanso_tracker_so)
endif()
