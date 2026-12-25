kanso_port_program(Melt
    PACKAGE_SECTION media
    PACKAGE_CATEGORY Multimedia-Audio
)
# Deskbar package link: kits this port calls.
if(TARGET Melt)
	target_link_libraries(Melt PRIVATE kanso_tracker_so)
endif()
