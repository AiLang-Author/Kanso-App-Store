kanso_port_program(DeskbarEyes
	PACKAGE_DATA Images
	PACKAGE_SECTION applets
	PACKAGE_CATEGORY Desktop-Input
	OUTPUT_NAME DeskbarEyes
)
# Deskbar package link: kits this port calls.
if(TARGET DeskbarEyes)
	target_link_libraries(DeskbarEyes PRIVATE kanso_translation_so)
endif()
