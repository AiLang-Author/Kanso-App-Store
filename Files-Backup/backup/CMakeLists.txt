kanso_port_program(Backup
    PACKAGE_SECTION utilities
    PACKAGE_CATEGORY Files-Backup
)
# Deskbar package link: kits this port calls.
if(TARGET Backup)
	target_link_libraries(Backup PRIVATE kanso_tracker_so)
endif()
