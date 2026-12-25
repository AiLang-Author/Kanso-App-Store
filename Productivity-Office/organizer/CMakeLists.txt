kanso_port_program(Organizer
	PACKAGE_SECTION productivity
	PACKAGE_CATEGORY Productivity-Office
	OUTPUT_NAME Organizer
)
# Deskbar package link: kits this port calls.
if(TARGET Organizer)
	target_link_libraries(Organizer PRIVATE kanso_tracker_so kanso_translation_so kanso_gl kanso_glu_so)
endif()
