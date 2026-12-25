kanso_port_program(TrackRunner
	PACKAGE_SECTION utilities
	PACKAGE_CATEGORY Files-Backup
	OUTPUT_NAME TrackRunner
)
# Deskbar package link: kits this port calls.
if(TARGET TrackRunner)
	target_link_libraries(TrackRunner PRIVATE kanso_tracker_so)
endif()
