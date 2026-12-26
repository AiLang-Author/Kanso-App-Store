# DRUMku 0.5.0, a native Haiku VST3 drum sampler.
# The Linux tree is https://github.com/rations/DRUMix (Cairo/X11, JACK).
# This desktop embeds a BView, so the port is the sibling
# https://github.com/rations/DRUMku (e2678ca8ab4f57c10a225650667d14469d86a294):
# the same sampler as a VST3 plug-in plus a Deskbar app, on the Media Kit.
#
# Sources stay in the checkout. The VST3 SDK is the same VST3-renku tree
# Kasen links. This file does not add_subdirectory() that SDK into the OS
# graph.
#
# The store archive is packed by pack-kpac.sh. Nothing here is signed.

# Outside sources: the folder App-Store-Scripts-Tools-Packager/fetch-sources.sh fills.
if(NOT KANSO_SOURCES_DIR)
	if(DEFINED ENV{KANSO_SOURCES_DIR})
		set(KANSO_SOURCES_DIR "$ENV{KANSO_SOURCES_DIR}")
	else()
		get_filename_component(KANSO_SOURCES_DIR
			"${CMAKE_CURRENT_SOURCE_DIR}/../../sources" ABSOLUTE)
	endif()
endif()

if(NOT DRUMKU_DIR)
	foreach(cand "${KANSO_SOURCES_DIR}/DRUMku")
		if(EXISTS "${cand}/source/drumview.cpp")
			set(DRUMKU_DIR "${cand}")
			break()
		endif()
	endforeach()
endif()
set(DRUMKU_DIR "${DRUMKU_DIR}" CACHE PATH
	"rations/DRUMku checkout. Not copied into this repo.")
if(NOT EXISTS "${DRUMKU_DIR}/source/drumview.cpp")
	message(STATUS "drumku skipped: run App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/drumku (see README.md)")
	return()
endif()

if(NOT DRUMKU_VST3_DIR)
	foreach(cand "${KANSO_SOURCES_DIR}/VST3-renku/vst3sdk")
		if(EXISTS "${cand}/public.sdk/source/vst/hosting/module_haiku.cpp")
			set(DRUMKU_VST3_DIR "${cand}")
			break()
		endif()
	endforeach()
endif()
set(DRUMKU_VST3_DIR "${DRUMKU_VST3_DIR}" CACHE PATH
	"VST3-renku vst3sdk directory. Shared with Kasen. Linked, not installed.")
if(NOT EXISTS "${DRUMKU_VST3_DIR}/public.sdk/source/vst/hosting/module_haiku.cpp")
	message(STATUS "drumku skipped: run App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/drumku (see README.md)")
	return()
endif()

include(ExternalProject)
ExternalProject_Add(drumku_host
	SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/host"
	BINARY_DIR "${CMAKE_BINARY_DIR}/ports/drumku-host"
	CMAKE_GENERATOR "Unix Makefiles"
	CMAKE_ARGS
		-DCMAKE_BUILD_TYPE=Release
		-DDRUMKU_DIR=${DRUMKU_DIR}
		-DVST3_SDK_DIR=${DRUMKU_VST3_DIR}
		-DKANSO_SRC=${CMAKE_SOURCE_DIR}/src/kanso
		-DKANSO_BUILD=${CMAKE_BINARY_DIR}
	BUILD_COMMAND ${CMAKE_COMMAND} -E env
		"PATH=<BINARY_DIR>/toolshim:${CMAKE_BINARY_DIR}/kanso-bin:$ENV{PATH}"
		"LD_LIBRARY_PATH=${CMAKE_BINARY_DIR}/kanso-lib:${CMAKE_BINARY_DIR}/src/kanso/libs/libkanso"
		${CMAKE_COMMAND} --build <BINARY_DIR> --target DRUMkuApp
	INSTALL_COMMAND ""
	BUILD_BYPRODUCTS
		"<BINARY_DIR>/bin/Release/DRUMku"
		"<BINARY_DIR>/VST3/Release/DRUMku.vst3/Contents/x86_64-haiku/DRUMku.so"
)
set_target_properties(drumku_host PROPERTIES EXCLUDE_FROM_ALL TRUE)
