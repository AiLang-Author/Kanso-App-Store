kanso_port_program(StyledEditPlus
	EXCLUDE TextDocumentTest.cpp
	PACKAGE_SECTION productivity
	PACKAGE_CATEGORY Productivity-Office
	OUTPUT_NAME StyledEditPlus
)

# For #include "..." the app's own headers come first: some share a name
# with a Kanso header. #include <...> still finds Kanso's.
set(_stylededitplus_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/app
	${CMAKE_CURRENT_SOURCE_DIR}/support
	${CMAKE_CURRENT_SOURCE_DIR}/textview
	${CMAKE_CURRENT_SOURCE_DIR}/edits_generic
	${CMAKE_CURRENT_SOURCE_DIR}/ui
	${CMAKE_CURRENT_SOURCE_DIR}/ui/Panels
	${CMAKE_CURRENT_SOURCE_DIR}/ui/Panels/FontPanel
)
list(TRANSFORM _stylededitplus_dirs PREPEND "SHELL:-iquote ")
target_compile_options(kanso_port_StyledEditPlus PRIVATE ${_stylededitplus_dirs})
if(TARGET StyledEditPlus)
	target_compile_options(StyledEditPlus PRIVATE ${_stylededitplus_dirs})
endif()
if(TARGET StyledEditPlus)
	target_link_libraries(StyledEditPlus PRIVATE kanso_tracker_so kanso_translation_so)
endif()
