kanso_port_program(FirstNight
	PACKAGE_NAME first-night
	PACKAGE_SECTION demos
	PACKAGE_CATEGORY Multimedia-Audio
	PACKAGE_MENU "First Night"
	PACKAGE_SUMMARY "Animated music video"
	PACKAGE_NET no
	PACKAGE_DATA data assets_tvg preview tvgkern.bin
)
# BMediaFile and BSoundPlayer live in the media kit.
if(TARGET FirstNight AND TARGET kanso_media)
	target_link_libraries(FirstNight PRIVATE
		$<TARGET_FILE:kanso_media> kanso_media_plugin)
	# BSoundPlayer plays straight to ALSA when there is no mixer node.
	if(KANSO_ASOUND)
		target_link_libraries(FirstNight PRIVATE ${KANSO_ASOUND})
	endif()
	add_dependencies(FirstNight kanso_media)
endif()

# The picture is an AILang program. It reads its files from the folder it is
# in, so it is installed beside them.
set(FIRST_NIGHT_AILANG "$ENV{KANSO_AILANG}")
if(FIRST_NIGHT_AILANG STREQUAL "")
	set(FIRST_NIGHT_AILANG "$ENV{HOME}/Ailang-Self-Hosting-/ailang.x")
endif()
if(NOT EXISTS "${FIRST_NIGHT_AILANG}")
	message(FATAL_ERROR "FirstNight: no AILang compiler at ${FIRST_NIGHT_AILANG}. "
		"Set KANSO_AILANG to ailang.x.")
endif()
# Kanso's compiler wrapper keeps the program to SSE2.
set(FIRST_NIGHT_AILANGC "${CMAKE_SOURCE_DIR}/src/kanso/init/ailangc.sh")
file(GLOB FIRST_NIGHT_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/player/*.ailang"
	"${CMAKE_CURRENT_SOURCE_DIR}/player/App/*.ailang")
set(FIRST_NIGHT_PLAYER "${CMAKE_CURRENT_BINARY_DIR}/note.x")
add_custom_command(OUTPUT "${FIRST_NIGHT_PLAYER}"
	COMMAND "${FIRST_NIGHT_AILANGC}" "${FIRST_NIGHT_AILANG}" note.ailang
		-o "${FIRST_NIGHT_PLAYER}"
	DEPENDS ${FIRST_NIGHT_SOURCES} "${FIRST_NIGHT_AILANG}" "${FIRST_NIGHT_AILANGC}"
	WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/player"
	COMMENT "AILang First Night player"
	VERBATIM)
# ALL: the system image builds this app too, without its package.
add_custom_target(first-night-player ALL DEPENDS "${FIRST_NIGHT_PLAYER}")
install(PROGRAMS "${FIRST_NIGHT_PLAYER}"
	DESTINATION usr/share/kanso/FirstNight
	COMPONENT kpac-first-night EXCLUDE_FROM_ALL)
if(TARGET kpac-first-night)
	add_dependencies(kpac-first-night first-night-player)
endif()
