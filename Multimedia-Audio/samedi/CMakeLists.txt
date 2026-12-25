kanso_port_program(Samedi
	PACKAGE_SECTION productivity
	PACKAGE_CATEGORY Multimedia-Audio
	OUTPUT_NAME Samedi
)
# Deskbar package link: kits this port calls.
if(TARGET Samedi)
	target_link_libraries(Samedi PRIVATE kanso_tracker_so)
	target_link_libraries(Samedi PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(Samedi kanso_media)
	target_link_libraries(Samedi PRIVATE $<TARGET_FILE:kanso_midi>)
	add_dependencies(Samedi kanso_midi)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(Samedi PRIVATE ${KANSO_ASOUND})
	endif()
endif()
