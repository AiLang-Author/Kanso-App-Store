kanso_port_program(HexVexed
    PACKAGE_DATA backgrounds
    PACKAGE_SECTION demos
    PACKAGE_CATEGORY Games
)
# Deskbar package link: kits this port calls.
if(TARGET HexVexed)
	target_link_libraries(HexVexed PRIVATE kanso_translation_so)
endif()
