message(FATAL_ERROR "Cinema is not built. Its sources are being merged into MediaPlayer: see ../INTEGRATION.md.")

# The build it had as a separate app, for reference.
kanso_port_program(Cinema
	PACKAGE_SECTION media
	PACKAGE_NET yes
	PACKAGE_SUMMARY "Play videos from YouTube and your network"
	LIBS kanso_media kanso_media_plugin avformat avcodec swscale swresample avutil
)
target_include_directories(kanso_port_Cinema PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/src)
if(TARGET Cinema)
	target_include_directories(Cinema PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/src)
endif()
