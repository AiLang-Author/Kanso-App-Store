kanso_port_program(PhantomLimb
	PACKAGE_SECTION media
	PACKAGE_CATEGORY Multimedia-Audio
	OUTPUT_NAME PhantomLimb
	DEFINES PI=3.141592
)
# Deskbar package link: kits this port calls.
if(TARGET PhantomLimb)
	target_link_libraries(PhantomLimb PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(PhantomLimb kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(PhantomLimb PRIVATE ${KANSO_ASOUND})
	endif()
endif()
