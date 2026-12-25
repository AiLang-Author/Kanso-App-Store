kanso_port_program(AMC
	PACKAGE_SECTION system
	PACKAGE_CATEGORY Multimedia-Audio
	OUTPUT_NAME AMC
	EXCLUDE set_attr.cpp
)
# Deskbar package link: kits this port calls.
if(TARGET AMC)
	target_link_libraries(AMC PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(AMC kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(AMC PRIVATE ${KANSO_ASOUND})
	endif()
endif()
