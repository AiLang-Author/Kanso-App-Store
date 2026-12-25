kanso_port_program(LocalSend
	PACKAGE_VERSION 1.6.0
	PACKAGE_SECTION internet
	PACKAGE_CATEGORY Internet-Networking
	PACKAGE_NET yes
	PACKAGE_SUMMARY "Share files with devices on your LAN"
	LIBS ssl crypto
	DEFINES HAVE_CONFIG_H
	EXCLUDE
		main_send.cpp
		main_receive.cpp
		TrackerAddon.cpp
		DeskbarReplicant.cpp
		test_board.cpp
		test_json.cpp
		test_multicast.cpp
		test_openssl.cpp
		test_receive.cpp
		test_tcp_http.cpp
)
target_include_directories(kanso_port_LocalSend PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/src)
if(TARGET LocalSend)
	target_include_directories(LocalSend PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src)
endif()
# Deskbar package link: kits this port calls.
if(TARGET LocalSend)
	target_link_libraries(LocalSend PRIVATE kanso_tracker_so kanso_bnetapi)
endif()
