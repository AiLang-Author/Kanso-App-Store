kanso_port_program(Ai4
	PACKAGE_SECTION demos
	PACKAGE_CATEGORY Multimedia-Audio
	OUTPUT_NAME Ai4
)
# Deskbar package link: kits this port calls.
if(TARGET Ai4)
	target_link_libraries(Ai4 PRIVATE kanso_tracker_so)
	target_link_libraries(Ai4 PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(Ai4 kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(Ai4 PRIVATE ${KANSO_ASOUND})
	endif()
endif()
