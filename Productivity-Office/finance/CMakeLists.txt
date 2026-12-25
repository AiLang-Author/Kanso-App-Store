kanso_port_program(Finance
	PACKAGE_SECTION productivity
	PACKAGE_CATEGORY Productivity-Office
	OUTPUT_NAME Finance
)
# Deskbar package link: kits this port calls.
if(TARGET Finance)
	target_link_libraries(Finance PRIVATE kanso_tracker_so kanso_translation_so)
endif()
