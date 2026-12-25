kanso_port_program(WakeUp
	PACKAGE_SECTION productivity
	PACKAGE_CATEGORY Productivity-Office
	OUTPUT_NAME WakeUp
)
# Deskbar package link: kits this port calls.
if(TARGET WakeUp)
	target_link_libraries(WakeUp PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(WakeUp kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(WakeUp PRIVATE ${KANSO_ASOUND})
	endif()
endif()
