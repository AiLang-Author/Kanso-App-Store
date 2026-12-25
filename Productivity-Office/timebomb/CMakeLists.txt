kanso_port_program(TimeBomb
	PACKAGE_DATA sounds
	PACKAGE_SECTION productivity
	PACKAGE_CATEGORY Productivity-Office
	OUTPUT_NAME TimeBomb
)
# Deskbar package link: kits this port calls.
if(TARGET TimeBomb)
	target_link_libraries(TimeBomb PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(TimeBomb kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(TimeBomb PRIVATE ${KANSO_ASOUND})
	endif()
endif()
