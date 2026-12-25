# Eventual is three programs that share the code in Libraries/.
set(_eventual_libs Activity CalendarControl CalendarModule Category Event
	PreferencesClasses TimeRepresentation Utilities)

function(_eventual_program target folder menu)
	kanso_port_program(${target}
		PACKAGE_SECTION productivity
		PACKAGE_MENU "${menu}"
		PACKAGE_CATEGORY Productivity-Office
		RDEFS ${folder}/Resources.rdef
		EXCLUDE ${ARGN}
	)
	foreach(name IN ITEMS kanso_port_${target} ${target})
		if(TARGET ${name})
			# For #include "..." only: Utilities.h is also a Kanso header.
			target_compile_options(${name} PRIVATE
				"SHELL:-iquote ${CMAKE_CURRENT_SOURCE_DIR}/${folder}")
			foreach(lib IN LISTS _eventual_libs)
				target_compile_options(${name} PRIVATE
					"SHELL:-iquote ${CMAKE_CURRENT_SOURCE_DIR}/Libraries/${lib}")
			endforeach()
		endif()
	endforeach()
	if(TARGET ${target})
		target_link_libraries(${target} PRIVATE kanso_tracker_so)
	endif()
endfunction()

_eventual_program(EventualEditor EventEditor "Eventual Editor"
	"EventServer/.*" "PreferencesPreflet/.*")
_eventual_program(EventualServer EventServer "Eventual Server"
	"EventEditor/.*" "PreferencesPreflet/.*")
_eventual_program(EventualPreferences PreferencesPreflet "Eventual Preferences"
	"EventEditor/.*" "EventServer/.*")
