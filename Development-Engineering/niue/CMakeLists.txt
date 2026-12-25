kanso_port_program(Niue
	PACKAGE_SECTION development
	PACKAGE_CATEGORY Development-Engineering
	OUTPUT_NAME Niue
	PACKAGE_DATA Documentation Skeleton
	EXCLUDE "Skeleton/.*"
)
# Deskbar package link: kits this port calls.
if(TARGET Niue)
	target_link_libraries(Niue PRIVATE kanso_tracker_so kanso_translation_so)
endif()
