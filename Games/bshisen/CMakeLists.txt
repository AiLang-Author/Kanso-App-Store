kanso_port_program(BShisen
	PACKAGE_SECTION games
	PACKAGE_CATEGORY Games
	OUTPUT_NAME BShisen
	PACKAGE_DATA tiles
)
# Deskbar package link: kits this port calls.
if(TARGET BShisen)
	target_link_libraries(BShisen PRIVATE kanso_translation_so)
	target_link_libraries(BShisen PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(BShisen kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(BShisen PRIVATE ${KANSO_ASOUND})
	endif()
endif()
