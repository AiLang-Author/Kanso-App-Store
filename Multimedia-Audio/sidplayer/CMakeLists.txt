kanso_port_program(SIDPlayer
	PACKAGE_SECTION media
	PACKAGE_CATEGORY Multimedia-Audio
	OUTPUT_NAME SIDPlayer
	DEFINES
		SID_PLAYER
		VERSION=\"4.4\"
)
# Deskbar package link: kits this port calls.
if(TARGET SIDPlayer)
	target_link_libraries(SIDPlayer PRIVATE kanso_translation_so)
	target_link_libraries(SIDPlayer PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(SIDPlayer kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(SIDPlayer PRIVATE ${KANSO_ASOUND})
	endif()
endif()
