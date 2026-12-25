kanso_port_program(CDPlayer
    PACKAGE_SECTION media
    PACKAGE_CATEGORY Multimedia-Audio
    PACKAGE_NET yes
)
# Deskbar package link: kits this port calls.
if(TARGET CDPlayer)
	target_link_libraries(CDPlayer PRIVATE kanso_translation_so kanso_bnetapi)
endif()
