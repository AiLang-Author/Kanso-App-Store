kanso_port_program(Atomo123
	PACKAGE_SECTION productivity
	PACKAGE_CATEGORY Productivity-Office
	PACKAGE_NET no
	PACKAGE_SUMMARY "Office spreadsheet and formula calc"
	DEFINES __HAIKU__
	LIBS kanso_tracker_so kanso_translation_so kanso_gl kanso_glu_so crypto expat
	EXCLUDE
		translators/.*
)
# The upstream Makefile writes this header from git, and git ignores it. A
# fresh checkout has no copy, so write one in the build folder.
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/generated/BuildInfo.h"
	CONTENT "#pragma once\n#define ATOMO123_GIT_COMMIT \"unknown\"\n")
set(_atomo_includes
	${CMAKE_CURRENT_BINARY_DIR}/generated
	${CMAKE_CURRENT_SOURCE_DIR}/ui/src
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Cell
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Formula
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Functions
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Excel
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/FileSys
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Vba
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Collections
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Misc-Classes
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Utils
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Config
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/bsl
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Metrowerks
	${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Stubs
)
target_include_directories(kanso_port_Atomo123 PRIVATE ${_atomo_includes})
if(TARGET Atomo123)
	target_include_directories(Atomo123 PRIVATE ${_atomo_includes})
endif()
