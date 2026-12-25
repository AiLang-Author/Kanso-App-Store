kanso_port_program(Scoundrel
	PACKAGE_SECTION demos
	PACKAGE_CATEGORY Games
	OUTPUT_NAME Scoundrel
)

# The app's own headers come first: some share a name with a Kanso header.
set(_scoundrel_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_include_directories(kanso_port_Scoundrel BEFORE PRIVATE ${_scoundrel_dirs})
if(TARGET Scoundrel)
	target_include_directories(Scoundrel BEFORE PRIVATE ${_scoundrel_dirs})
endif()
if(TARGET Scoundrel)
	target_link_libraries(Scoundrel PRIVATE kanso_translation_so
		$<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(Scoundrel kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(Scoundrel PRIVATE ${KANSO_ASOUND})
	endif()
endif()
