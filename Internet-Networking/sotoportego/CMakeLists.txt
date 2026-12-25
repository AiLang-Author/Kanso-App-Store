kanso_port_program(Sotoportego
	PACKAGE_SECTION internet
	PACKAGE_CATEGORY Internet-Networking
	PACKAGE_NET yes
	PACKAGE_SUMMARY "VPN client for OpenVPN, WireGuard, and Tailscale"
	EXCLUDE
		src/server/.*
		src/cli/.*
		src/backend/.*
		src/common/CountryCentroids.cpp
		src/common/TSConfig.cpp
		src/common/WireGuardRoutes.cpp
)
target_include_directories(kanso_port_Sotoportego PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/src/gui
	${CMAKE_CURRENT_SOURCE_DIR}/src/common)
if(TARGET Sotoportego)
	target_include_directories(Sotoportego PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src/gui
		${CMAKE_CURRENT_SOURCE_DIR}/src/common)
endif()
# Deskbar package link: kits this port calls.
if(TARGET Sotoportego)
	target_link_libraries(Sotoportego PRIVATE kanso_tracker_so kanso_translation_so)
endif()
