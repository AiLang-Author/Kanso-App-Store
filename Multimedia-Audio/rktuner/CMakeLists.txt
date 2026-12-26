# rktuner 0.5.0, a native Haiku LV2 chromatic tuner.
# The Linux tree is https://github.com/rations/lvtuner (Cairo/X11).
# This port is https://github.com/rations/rktuner
# (1688c96801d500f3e33616b61db59ce0a8559eb2): the DSP plus the BView UI
# Kasen loads as HaikuUI. The Deskbar app is the LV2-renku host stack and
# is not packaged.
#
# Sources stay in the checkout. LV2 headers come from the LV2-renku stage
# Kasen already built. Nothing here is signed.

# Outside sources: the folder App-Store-Scripts-Tools-Packager/fetch-sources.sh fills.
if(NOT KANSO_SOURCES_DIR)
	if(DEFINED ENV{KANSO_SOURCES_DIR})
		set(KANSO_SOURCES_DIR "$ENV{KANSO_SOURCES_DIR}")
	else()
		get_filename_component(KANSO_SOURCES_DIR
			"${CMAKE_CURRENT_SOURCE_DIR}/../../sources" ABSOLUTE)
	endif()
endif()

if(NOT RKTUNER_DIR)
	foreach(cand "${KANSO_SOURCES_DIR}/rktuner")
		if(EXISTS "${cand}/src/rktuner_ui.cpp")
			set(RKTUNER_DIR "${cand}")
			break()
		endif()
	endforeach()
endif()
set(RKTUNER_DIR "${RKTUNER_DIR}" CACHE PATH
	"rations/rktuner checkout. Not copied into this repo.")
if(NOT EXISTS "${RKTUNER_DIR}/src/rktuner_ui.cpp")
	message(STATUS "rktuner skipped: run App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/rktuner (see README.md)")
	return()
endif()

if(NOT RKTUNER_LV2_STAGE)
	foreach(cand "${KANSO_SOURCES_DIR}/LV2-renku/build/stage")
		if(EXISTS "${cand}/lib/pkgconfig/lv2.pc")
			set(RKTUNER_LV2_STAGE "${cand}")
			break()
		endif()
	endforeach()
endif()
set(RKTUNER_LV2_STAGE "${RKTUNER_LV2_STAGE}" CACHE PATH
	"LV2-renku build/stage. Headers only.")
if(NOT EXISTS "${RKTUNER_LV2_STAGE}/lib/pkgconfig/lv2.pc")
	message(STATUS "rktuner skipped: run App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/rktuner (see README.md)")
	return()
endif()

set(RKTUNER_BUNDLE "${CMAKE_BINARY_DIR}/ports/rktuner/rktuner.lv2")
add_custom_target(rktuner_host
	COMMAND ${CMAKE_COMMAND} -E env
		RKTUNER_DIR=${RKTUNER_DIR}
		RKTUNER_LV2_STAGE=${RKTUNER_LV2_STAGE}
		KANSO_SRC=${CMAKE_SOURCE_DIR}/src/kanso
		KANSO_BUILD=${CMAKE_BINARY_DIR}
		OUT=${RKTUNER_BUNDLE}
		${CMAKE_MAKE_PROGRAM} -f ${CMAKE_CURRENT_SOURCE_DIR}/host/Makefile
	BYPRODUCTS
		"${RKTUNER_BUNDLE}/rktuner.so"
		"${RKTUNER_BUNDLE}/rktuner_ui.so"
	VERBATIM
)
set_target_properties(rktuner_host PROPERTIES EXCLUDE_FROM_ALL TRUE)
