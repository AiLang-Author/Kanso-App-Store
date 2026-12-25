kanso_port_program(GoingDown
	PACKAGE_SECTION internet
	PACKAGE_CATEGORY Internet-Networking
	PACKAGE_NET yes
	OUTPUT_NAME GoingDown
)
# Deskbar package link: kits this port calls.
if(TARGET GoingDown)
	target_link_libraries(GoingDown PRIVATE kanso_bnetapi)
endif()
