kanso_port_program(LANterna
	PACKAGE_SECTION internet
	PACKAGE_CATEGORY Internet-Networking
	PACKAGE_NET yes
	PACKAGE_SUMMARY "See every device on your LAN"
	LIBS ssl crypto
	EXCLUDE main.cpp
)
target_include_directories(kanso_port_LANterna PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/src)
if(TARGET LANterna)
	target_include_directories(LANterna PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src)
endif()
# Deskbar package link: kits this port calls.
if(TARGET LANterna)
	target_link_libraries(LANterna PRIVATE kanso_tracker_so kanso_bnetapi)
endif()
