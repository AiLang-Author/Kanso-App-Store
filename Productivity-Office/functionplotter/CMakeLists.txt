kanso_port_program(FunctionPlotter
    PACKAGE_SECTION productivity
    PACKAGE_CATEGORY Productivity-Office
)
# Deskbar package link: kits this port calls.
if(TARGET FunctionPlotter)
	target_link_libraries(FunctionPlotter PRIVATE kanso_tracker_so kanso_translation_so)
endif()
