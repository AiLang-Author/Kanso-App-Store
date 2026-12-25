kanso_port_program(VNCViewer
	PACKAGE_SECTION internet
	PACKAGE_CATEGORY Internet-Networking
	PACKAGE_NET yes
	OUTPUT_NAME VNCViewer
)
# Deskbar package link: kits this port calls.
if(TARGET VNCViewer)
	target_link_libraries(VNCViewer PRIVATE kanso_translation_so z)
endif()
