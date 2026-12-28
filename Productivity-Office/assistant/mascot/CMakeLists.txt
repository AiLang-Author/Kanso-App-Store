# The door is its own executable. The port glob would link its main
# into Assistant.so beside the mascot.
kanso_port_program(Assistant
	PACKAGE_SECTION applets
	PACKAGE_SUMMARY "Desk assistant"
	PACKAGE_NET yes
	PACKAGE_REQUIRES "searxng >= 2026.12.23" "first-night >= 1.0.0"
	EXCLUDE assistant-api.c
)

find_package(CURL REQUIRED)
add_executable(assistant-api assistant-api.c)
target_link_libraries(assistant-api PRIVATE CURL::libcurl)

# The program that calls the model. assistant-api starts it. KansoShared
# does not know this target, so the output folder is named here.
find_library(ASSISTANT_PQ_LIBRARY pq)
find_path(ASSISTANT_PQ_INCLUDE libpq-fe.h PATH_SUFFIXES postgresql)
if(ASSISTANT_PQ_LIBRARY AND ASSISTANT_PQ_INCLUDE)
	add_executable(assistant-host ../desk/host/assistant-host.c)
	target_compile_definitions(assistant-host PRIVATE _GNU_SOURCE)
	target_include_directories(assistant-host PRIVATE ${ASSISTANT_PQ_INCLUDE})
	target_link_libraries(assistant-host PRIVATE CURL::libcurl ${ASSISTANT_PQ_LIBRARY})
	target_link_options(assistant-host PRIVATE "-Wl,-z,defs")
	set_target_properties(assistant-host PROPERTIES
		RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/kanso-bin")
else()
	message(STATUS "assistant-host: libpq not found, skipping")
endif()

# KansoShared places assistant-api in kanso-bin. KANSO_BIN_DIR does not exist
# until after the app directories are added.

# The animated figure. An AILang program draws it from the SVG strips in
# ../data/motion. Without the program or the strips the Assistant falls back
# to shaking one still picture, so a build that lacks either one fails here.
set(ASSISTANT_FACE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../face/arcade")
file(GLOB ASSISTANT_STRIPS CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/../data/motion/assets/kanso/*-strip.svg")
list(LENGTH ASSISTANT_STRIPS ASSISTANT_STRIP_COUNT)
if(NOT ASSISTANT_STRIP_COUNT EQUAL 259)
	message(FATAL_ERROR "Assistant: ${ASSISTANT_STRIP_COUNT} motion strips in "
		"data/motion/assets/kanso, expected 259")
endif()
set(ASSISTANT_AILANG "$ENV{KANSO_AILANG}")
if(ASSISTANT_AILANG STREQUAL "")
	set(ASSISTANT_AILANG "$ENV{HOME}/Ailang-Self-Hosting-/ailang.x")
endif()
if(NOT EXISTS "${ASSISTANT_AILANG}")
	message(FATAL_ERROR "Assistant: no AILang compiler at ${ASSISTANT_AILANG}. "
		"Set KANSO_AILANG to ailang.x.")
endif()
# Kanso's compiler wrapper keeps the program to SSE2.
set(ASSISTANT_AILANGC "${CMAKE_SOURCE_DIR}/src/kanso/init/ailangc.sh")
file(GLOB ASSISTANT_FACE_SOURCES CONFIGURE_DEPENDS
	"${ASSISTANT_FACE_DIR}/*.ailang"
	"${ASSISTANT_FACE_DIR}/App/*.ailang"
	"${ASSISTANT_FACE_DIR}/Game/*.ailang")
set(ASSISTANT_FACE "${CMAKE_BINARY_DIR}/kanso-bin/assistant-face")
add_custom_command(OUTPUT "${ASSISTANT_FACE}"
	COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/kanso-bin"
	COMMAND "${ASSISTANT_AILANGC}" "${ASSISTANT_AILANG}" assistant_face.ailang
		-o "${ASSISTANT_FACE}"
	DEPENDS ${ASSISTANT_FACE_SOURCES} "${ASSISTANT_AILANG}" "${ASSISTANT_AILANGC}"
	WORKING_DIRECTORY "${ASSISTANT_FACE_DIR}"
	COMMENT "AILang assistant-face"
	VERBATIM)
add_custom_target(assistant-face ALL DEPENDS "${ASSISTANT_FACE}")

# The package carries everything the image does: the door, the host, the
# renderer, and the data folder with the stills, strips and update script.
set(ASSISTANT_KPAC COMPONENT kpac-assistant EXCLUDE_FROM_ALL)
set(_ASSISTANT_INSTALL_TARGETS assistant-api)
if(TARGET assistant-host)
	list(APPEND _ASSISTANT_INSTALL_TARGETS assistant-host)
endif()
install(TARGETS ${_ASSISTANT_INSTALL_TARGETS}
	RUNTIME DESTINATION usr/bin ${ASSISTANT_KPAC})
install(PROGRAMS "${ASSISTANT_FACE}" DESTINATION usr/bin ${ASSISTANT_KPAC})
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../data/"
	DESTINATION usr/share/kanso/assistant ${ASSISTANT_KPAC})
if(TARGET kpac-assistant)
	set(_ASSISTANT_DEPS assistant-api assistant-face)
	if(TARGET assistant-host)
		list(APPEND _ASSISTANT_DEPS assistant-host)
	endif()
	add_dependencies(kpac-assistant ${_ASSISTANT_DEPS})
endif()
