# NAMku 0.5.0, the RenkuOS Neural Amp Modeler.
# The Linux tree is https://github.com/rations/NAMix (Cairo/X11, JACK).
# This desktop embeds a BView, so the port is the sibling
# https://github.com/rations/NAMku (41ace163028d9dd4007980d6eed56db697895f15):
# the same modeller as a VST3 plug-in plus a Deskbar app, on the Media Kit.
# Presets are .kasenpreset. Kasen already speaks INamFileLoader.
#
# Sources stay in the checkouts. Eigen is vendored inside NAMku, and the
# VST3 SDK is the same VST3-renku tree Kasen links. This file does not
# add_subdirectory() either one into the OS graph: NAMku's cmake creates
# targets named be, tracker, and sdk, and the OS kits do not have those
# names when the ports are added.
#
# The store archive is not produced here yet. Build the app with the
# namku_host target. Nothing is signed.

# Outside sources: the folder App-Store-Scripts-Tools-Packager/fetch-sources.sh fills.
if(NOT KANSO_SOURCES_DIR)
	if(DEFINED ENV{KANSO_SOURCES_DIR})
		set(KANSO_SOURCES_DIR "$ENV{KANSO_SOURCES_DIR}")
	else()
		get_filename_component(KANSO_SOURCES_DIR
			"${CMAKE_CURRENT_SOURCE_DIR}/../../sources" ABSOLUTE)
	endif()
endif()

if(NOT NAMKU_DIR)
	foreach(cand "${KANSO_SOURCES_DIR}/NAMku")
		if(EXISTS "${cand}/source/namview.cpp")
			set(NAMKU_DIR "${cand}")
			break()
		endif()
	endforeach()
endif()
set(NAMKU_DIR "${NAMKU_DIR}" CACHE PATH
	"rations/NAMku checkout. Not copied into this repo.")
if(NOT EXISTS "${NAMKU_DIR}/source/namview.cpp")
	message(STATUS "namku skipped: run App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/namku (see README.md)")
	return()
endif()

if(NOT NAMKU_VST3_DIR)
	foreach(cand "${KANSO_SOURCES_DIR}/VST3-renku/vst3sdk")
		if(EXISTS "${cand}/public.sdk/source/vst/hosting/module.cpp")
			set(NAMKU_VST3_DIR "${cand}")
			break()
		endif()
	endforeach()
endif()
set(NAMKU_VST3_DIR "${NAMKU_VST3_DIR}" CACHE PATH
	"VST3-renku vst3sdk directory. Shared with Kasen. Linked, not installed.")
if(NOT EXISTS "${NAMKU_VST3_DIR}/public.sdk/source/vst/hosting/module.cpp")
	message(STATUS "namku skipped: run App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/namku (see README.md)")
	return()
endif()

include(ExternalProject)
ExternalProject_Add(namku_host
	SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/host"
	BINARY_DIR "${CMAKE_BINARY_DIR}/ports/namku-host"
	CMAKE_GENERATOR "Unix Makefiles"
	CMAKE_ARGS
		-DCMAKE_BUILD_TYPE=Release
		-DNAMKU_DIR=${NAMKU_DIR}
		-DVST3_SDK_DIR=${NAMKU_VST3_DIR}
		-DKANSO_SRC=${CMAKE_SOURCE_DIR}/src/kanso
		-DKANSO_BUILD=${CMAKE_BINARY_DIR}
	BUILD_COMMAND ${CMAKE_COMMAND} -E env
		"PATH=<BINARY_DIR>/toolshim:${CMAKE_BINARY_DIR}/kanso-bin:$ENV{PATH}"
		"LD_LIBRARY_PATH=${CMAKE_BINARY_DIR}/kanso-lib:${CMAKE_BINARY_DIR}/src/kanso/libs/libkanso"
		${CMAKE_COMMAND} --build <BINARY_DIR> --target NAMkuApp
	INSTALL_COMMAND ""
	BUILD_BYPRODUCTS
		"<BINARY_DIR>/bin/Release/NAMku"
		"<BINARY_DIR>/VST3/Release/NAMku.vst3/Contents/x86_64-haiku/NAMku.so"
)
set_target_properties(namku_host PROPERTIES EXCLUDE_FROM_ALL TRUE)
