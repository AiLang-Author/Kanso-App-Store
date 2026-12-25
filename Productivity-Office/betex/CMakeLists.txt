kanso_port_program(BeTeX
    PACKAGE_SECTION productivity
    PACKAGE_CATEGORY Productivity-Office
)
target_include_directories(kanso_port_BeTeX BEFORE PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/Src/Headers
	${CMAKE_CURRENT_SOURCE_DIR}/Src/Headers/iconheaders
	${CMAKE_CURRENT_SOURCE_DIR}/Src/Source)
if(TARGET BeTeX)
	target_include_directories(BeTeX BEFORE PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/Src/Headers
		${CMAKE_CURRENT_SOURCE_DIR}/Src/Headers/iconheaders
		${CMAKE_CURRENT_SOURCE_DIR}/Src/Source)
endif()
if(TARGET BeTeX)
	target_link_libraries(BeTeX PRIVATE kanso_tracker_so kanso_translation_so)
endif()
