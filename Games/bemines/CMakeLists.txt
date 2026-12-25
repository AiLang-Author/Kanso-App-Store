kanso_port_program(BeMines
	PACKAGE_DATA themes
	PACKAGE_SECTION demos
	PACKAGE_CATEGORY Games
	OUTPUT_NAME BeMines
)
# Deskbar package link: kits this port calls.
if(TARGET BeMines)
	target_link_libraries(BeMines PRIVATE kanso_translation_so)
	target_link_libraries(BeMines PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(BeMines kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(BeMines PRIVATE ${KANSO_ASOUND})
	endif()
endif()
