kanso_port_program(BeBattle
    PACKAGE_DATA bmp
    PACKAGE_SECTION demos
    PACKAGE_CATEGORY Games
)
# Deskbar package link: kits this port calls.
if(TARGET BeBattle)
	target_link_libraries(BeBattle PRIVATE kanso_translation_so)
endif()
