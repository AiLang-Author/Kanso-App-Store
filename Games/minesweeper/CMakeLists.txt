kanso_port_program(Minesweeper
	PACKAGE_SECTION demos
	PACKAGE_CATEGORY Games
	OUTPUT_NAME Minesweeper
)
# Deskbar package link: kits this port calls.
if(TARGET Minesweeper)
	target_link_libraries(Minesweeper PRIVATE kanso_translation_so)
	target_link_libraries(Minesweeper PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(Minesweeper kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(Minesweeper PRIVATE ${KANSO_ASOUND})
	endif()
endif()
