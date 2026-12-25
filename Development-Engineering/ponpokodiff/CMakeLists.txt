# DirectoryData.cpp is not in the upstream Makefile. It does not
# compile, and nothing else includes it.
kanso_port_program(PonpokoDiff
    PACKAGE_SECTION development
    PACKAGE_CATEGORY Development-Engineering
    EXCLUDE DirectoryData.cpp
)
# Deskbar package link: kits this port calls.
if(TARGET PonpokoDiff)
	target_link_libraries(PonpokoDiff PRIVATE kanso_tracker_so)
endif()
