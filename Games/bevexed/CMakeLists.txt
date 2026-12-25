kanso_port_program(BeVexed
    PACKAGE_DATA backgrounds
    PACKAGE_SECTION demos
    PACKAGE_CATEGORY Games
)
# Deskbar package link: kits this port calls.
if(TARGET BeVexed)
	target_link_libraries(BeVexed PRIVATE kanso_translation_so)
endif()
