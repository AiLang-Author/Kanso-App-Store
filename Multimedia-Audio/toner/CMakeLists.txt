kanso_port_program(Toner
    PACKAGE_SECTION media
    PACKAGE_CATEGORY Multimedia-Audio
)
# Deskbar package link: kits this port calls.
if(TARGET Toner)
	target_link_libraries(Toner PRIVATE kanso_translation_so)
	target_link_libraries(Toner PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(Toner kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(Toner PRIVATE ${KANSO_ASOUND})
	endif()
endif()
