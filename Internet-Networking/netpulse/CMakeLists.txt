kanso_port_program(NetPulse
    PACKAGE_SECTION internet
    PACKAGE_CATEGORY Internet-Networking
    PACKAGE_NET yes
)
# Deskbar package link: kits this port calls.
if(TARGET NetPulse)
	target_link_libraries(NetPulse PRIVATE kanso_bnetapi)
endif()
