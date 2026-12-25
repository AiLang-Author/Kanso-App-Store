kanso_port_program(FilWip
    PACKAGE_DATA Plugins
    PACKAGE_SECTION utilities
    PACKAGE_CATEGORY Files-Backup
)
# Deskbar package link: kits this port calls.
if(TARGET FilWip)
	target_link_libraries(FilWip PRIVATE kanso_tracker_so)
endif()
