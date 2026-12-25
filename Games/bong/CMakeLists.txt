kanso_port_program(Bong
    PACKAGE_SECTION demos
    PACKAGE_CATEGORY Games
)
# Deskbar package link: kits this port calls.
if(TARGET Bong)
	target_link_libraries(Bong PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(Bong kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(Bong PRIVATE ${KANSO_ASOUND})
	endif()
endif()
