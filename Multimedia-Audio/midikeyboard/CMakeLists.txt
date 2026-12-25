kanso_port_program(MIDIKeyboard
	PACKAGE_SECTION media
	PACKAGE_CATEGORY Multimedia-Audio
	OUTPUT_NAME MIDIKeyboard
)
# Deskbar package link: kits this port calls.
if(TARGET MIDIKeyboard)
	target_link_libraries(MIDIKeyboard PRIVATE $<TARGET_FILE:kanso_midi>)
	add_dependencies(MIDIKeyboard kanso_midi)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(MIDIKeyboard PRIVATE ${KANSO_ASOUND})
	endif()
endif()
