kanso_port_program(Attrify
	PACKAGE_SECTION utilities
	PACKAGE_CATEGORY Files-Backup
	OUTPUT_NAME Attrify
)
# Deskbar package link: kits this port calls.
if(TARGET Attrify)
	target_link_libraries(Attrify PRIVATE kanso_tracker_so)
endif()
