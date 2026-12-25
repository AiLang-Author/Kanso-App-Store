kanso_port_program(Fortuna
	PACKAGE_SECTION demos
	PACKAGE_CATEGORY Games
	OUTPUT_NAME Fortuna
)

set(_fortuna_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_include_directories(kanso_port_Fortuna PRIVATE ${_fortuna_dirs})
if(TARGET Fortuna)
	target_include_directories(Fortuna PRIVATE ${_fortuna_dirs})
endif()
