# The Tracker add-on is a separate shared module and is not in this build.
kanso_port_program(PecoRename
    PACKAGE_SECTION utilities
    PACKAGE_CATEGORY Files-Backup
)
# Deskbar package link: kits this port calls.
if(TARGET PecoRename)
	target_link_libraries(PecoRename PRIVATE kanso_tracker_so kanso_translation_so)
endif()
