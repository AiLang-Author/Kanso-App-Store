kanso_port_program(Microbe
	PACKAGE_SECTION development
	PACKAGE_CATEGORY Development-Engineering
	OUTPUT_NAME Microbe
)
# Deskbar package link: kits this port calls.
if(TARGET Microbe)
	target_link_libraries(Microbe PRIVATE kanso_tracker_so)
endif()
