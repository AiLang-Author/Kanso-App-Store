kanso_port_program(BDirectConnect
	PACKAGE_SECTION internet
	PACKAGE_CATEGORY Internet-Networking
	PACKAGE_NET yes
	OUTPUT_NAME BDirectConnect
	DEFINES BONE_BUILD CLIENT_TO_CLIENT_COMMUNICATION
)
# Deskbar package link: kits this port calls.
if(TARGET BDirectConnect)
	target_link_libraries(BDirectConnect PRIVATE kanso_translation_so)
endif()
