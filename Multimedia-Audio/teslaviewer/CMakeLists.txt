kanso_port_program(TeslaViewer
	PACKAGE_VERSION 1.1.1
	PACKAGE_SECTION media
	PACKAGE_CATEGORY Multimedia-Audio
	PACKAGE_NET yes
	PACKAGE_SUMMARY "Review Tesla Sentry and dashcam video recordings"
	LIBS kanso_media kanso_media_plugin
)
target_include_directories(kanso_port_TeslaViewer PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/src)
if(TARGET TeslaViewer)
	target_include_directories(TeslaViewer PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src)
endif()
# Deskbar package link: kits this port calls.
if(TARGET TeslaViewer)
	target_link_libraries(TeslaViewer PRIVATE kanso_tracker_so)
endif()
