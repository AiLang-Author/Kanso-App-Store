kanso_port_program(VWGet
    PACKAGE_SECTION internet
    PACKAGE_CATEGORY Internet-Networking
    PACKAGE_NET yes
)
# Deskbar package link: kits this port calls.
if(TARGET VWGet)
	target_link_libraries(VWGet PRIVATE kanso_tracker_so)
endif()
