kanso_port_program(Resourcer
	PACKAGE_SECTION development
	PACKAGE_CATEGORY Development-Engineering
	OUTPUT_NAME Resourcer
	EXCLUDE
		"editors/.+"
		"reslib/.+"
)
# Deskbar package link: kits this port calls.
if(TARGET Resourcer)
	target_link_libraries(Resourcer PRIVATE kanso_tracker_so kanso_translation_so)
endif()
