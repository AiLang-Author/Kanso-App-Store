kanso_port_program(TaskManager
	NO_PACKAGE
	PACKAGE_SECTION system
	PACKAGE_CATEGORY System-Utilities
	OUTPUT_NAME TaskManager
)
# Deskbar package link: kits this port calls.
if(TARGET TaskManager)
	target_link_libraries(TaskManager PRIVATE kanso_tracker_so)
endif()
