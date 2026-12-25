kanso_port_program(DeeperPeople
    PACKAGE_SECTION productivity
    PACKAGE_CATEGORY Productivity-Office
)
# Deskbar package link: kits this port calls.
if(TARGET DeeperPeople)
	target_link_libraries(DeeperPeople PRIVATE kanso_tracker_so)
endif()
