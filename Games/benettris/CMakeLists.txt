kanso_port_program(BeNetTris
	PACKAGE_DATA Data
	PACKAGE_SECTION games
	PACKAGE_CATEGORY Games
	PACKAGE_NET yes
	OUTPUT_NAME BeNetTris
)

set(_benettris_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/Application
	${CMAKE_CURRENT_SOURCE_DIR}/ColorMenuItem
	${CMAKE_CURRENT_SOURCE_DIR}/Debug
	${CMAKE_CURRENT_SOURCE_DIR}/Fenetres
	${CMAKE_CURRENT_SOURCE_DIR}/FieldClasses
	${CMAKE_CURRENT_SOURCE_DIR}/Network
	${CMAKE_CURRENT_SOURCE_DIR}/Preferences
	${CMAKE_CURRENT_SOURCE_DIR}/Share
	${CMAKE_CURRENT_SOURCE_DIR}/Views
)
target_include_directories(kanso_port_BeNetTris PRIVATE ${_benettris_dirs})
if(TARGET BeNetTris)
	target_include_directories(BeNetTris PRIVATE ${_benettris_dirs})
endif()
# Deskbar package link: kits this port calls.
if(TARGET BeNetTris)
	target_link_libraries(BeNetTris PRIVATE kanso_tracker_so kanso_translation_so)
	target_link_libraries(BeNetTris PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(BeNetTris kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(BeNetTris PRIVATE ${KANSO_ASOUND})
	endif()
endif()
