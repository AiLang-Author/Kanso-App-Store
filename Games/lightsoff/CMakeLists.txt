kanso_port_program(LightsOff
	PACKAGE_DATA media
	PACKAGE_SECTION demos
	PACKAGE_CATEGORY Games
	OUTPUT_NAME LightsOff
)
# Deskbar package link: kits this port calls.
if(TARGET LightsOff)
	target_link_libraries(LightsOff PRIVATE kanso_translation_so)
	target_link_libraries(LightsOff PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(LightsOff kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(LightsOff PRIVATE ${KANSO_ASOUND})
	endif()
endif()
