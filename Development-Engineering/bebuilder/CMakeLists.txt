# Makefile sources live under V0.5.2BeBuilder and Kernel.
# The older editor and the add-on tree are not the recipe build.
kanso_port_program(BeBuilder
	RDEFS bebuilder.rdef
	PACKAGE_SECTION development
	PACKAGE_CATEGORY Development-Engineering
	OUTPUT_NAME BeBuilder
)

set(_bebuilder_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/V0.5.2BeBuilder
	${CMAKE_CURRENT_SOURCE_DIR}/V0.5.2BeBuilder/CodeGenerator
	${CMAKE_CURRENT_SOURCE_DIR}/V0.5.2BeBuilder/Component
	${CMAKE_CURRENT_SOURCE_DIR}/V0.5.2BeBuilder/PropertyEditor
	${CMAKE_CURRENT_SOURCE_DIR}/Kernel
)
target_include_directories(kanso_port_BeBuilder PRIVATE ${_bebuilder_dirs})
if(TARGET BeBuilder)
	target_include_directories(BeBuilder PRIVATE ${_bebuilder_dirs})
endif()
# Deskbar package link: kits this port calls.
if(TARGET BeBuilder)
	target_link_libraries(BeBuilder PRIVATE kanso_tracker_so kanso_translation_so)
endif()
