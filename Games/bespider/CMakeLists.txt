kanso_port_program(BeSpider
	PACKAGE_SECTION games
	PACKAGE_CATEGORY Games
	OUTPUT_NAME BeSpider
)
# Deskbar package link: kits this port calls.
if(TARGET BeSpider)
	target_link_libraries(BeSpider PRIVATE kanso_translation_so)
	target_link_libraries(BeSpider PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(BeSpider kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(BeSpider PRIVATE ${KANSO_ASOUND})
	endif()
endif()
