kanso_port_program(SuperFreeCell
	PACKAGE_SECTION demos
	PACKAGE_CATEGORY Games
	OUTPUT_NAME SuperFreeCell
)
# Deskbar package link: kits this port calls.
if(TARGET SuperFreeCell)
	target_link_libraries(SuperFreeCell PRIVATE kanso_translation_so)
endif()
