kanso_port_program(VirtualBeLive
	PACKAGE_SECTION demos
	PACKAGE_CATEGORY Multimedia-Audio
	OUTPUT_NAME VirtualBeLive
)

set(_vbl_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/sources
	${CMAKE_CURRENT_SOURCE_DIR}/sources/interface
	${CMAKE_CURRENT_SOURCE_DIR}/sources/nodes
	${CMAKE_CURRENT_SOURCE_DIR}/sources/utils
)
target_include_directories(kanso_port_VirtualBeLive PRIVATE ${_vbl_dirs})
if(TARGET VirtualBeLive)
	target_include_directories(VirtualBeLive PRIVATE ${_vbl_dirs})
endif()
# Deskbar package link: kits this port calls.
if(TARGET VirtualBeLive)
	target_link_libraries(VirtualBeLive PRIVATE kanso_tracker_so kanso_translation_so)
	target_link_libraries(VirtualBeLive PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(VirtualBeLive kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(VirtualBeLive PRIVATE ${KANSO_ASOUND})
	endif()
endif()
