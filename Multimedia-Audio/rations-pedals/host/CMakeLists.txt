cmake_minimum_required(VERSION 3.25)
project(rations-pedals-host LANGUAGES C CXX)

# Rations Pedals are five pedals as VST3s. Upstream paints with Cairo and embeds
# an X11 window. This host forces the Haiku SDK layout (Contents/x86_64-haiku)
# and a BView. The Cairo canvas stays; the view blits that surface.

if(NOT RPEDALS_DIR)
	message(FATAL_ERROR "RPEDALS_DIR is not set")
endif()
if(NOT VST3_SDK_DIR)
	message(FATAL_ERROR "VST3_SDK_DIR is not set")
endif()
# KANSO_LIBS is the folder with libbe.so.
if(NOT KANSO_LIBS AND KANSO_BUILD)
	set(KANSO_LIBS "${KANSO_BUILD}/kanso-lib")
endif()
if(NOT KANSO_SRC OR NOT KANSO_LIBS)
	message(FATAL_ERROR "KANSO_SRC and KANSO_LIBS are required")
endif()
if(NOT EXISTS "${RPEDALS_DIR}/src/common/pedalview.h")
	message(FATAL_ERROR "RPEDALS_DIR is not a rations-pedals checkout")
endif()
if(NOT EXISTS "${VST3_SDK_DIR}/public.sdk/source/vst/hosting/module_haiku.cpp")
	message(FATAL_ERROR "VST3_SDK_DIR is not VST3-renku")
endif()

set(HAIKU ON CACHE BOOL "Kasen loads Contents/x86_64-haiku" FORCE)
set(SMTG_CREATE_MODULE_INFO OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
set(VST3_SDK_DIR "${VST3_SDK_DIR}" CACHE PATH "" FORCE)
set(RPEDALS_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(RPEDALS_BUILD_STANDALONES OFF CACHE BOOL "" FORCE)
# The view is shared with NAMp Rations. Here is only what differs.
set(_view "${CMAKE_CURRENT_SOURCE_DIR}/../../namp/haiku")
set(RPEDALS_HAIKU_VIEW_SOURCES "${_view}/platform/haikuplugview.cpp")
include_directories(BEFORE "${CMAKE_CURRENT_SOURCE_DIR}/../haiku" "${_view}")

include_directories(BEFORE
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/libs/include/flat
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/locale
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/kits/translation
	${KANSO_SRC}/kits/tracker
	${KANSO_SRC}/kits/media
	${KANSO_SRC}/libs/libkanso
)
add_compile_options(-Wno-multichar -fPIC)
# __linux__ is also defined on this host, and fplatform.h tests it before
# __HAIKU__, so SMTG_OS_HAIKU stays 0. RPEDALS_HAIKU_VIEW is the switch
# plugview.h uses to pick the BView canvas.
add_compile_definitions(__HAIKU__ RPEDALS_HAIKU_VIEW)

function(rpedals_import name path kind)
	if(NOT EXISTS "${path}")
		message(FATAL_ERROR "Rations Pedals: missing ${kind} library ${path}")
	endif()
	if(NOT TARGET ${name})
		add_library(${name} ${kind} IMPORTED GLOBAL)
		set_target_properties(${name} PROPERTIES IMPORTED_LOCATION "${path}")
	endif()
endfunction()
rpedals_import(be ${KANSO_LIBS}/libbe.so SHARED)

add_subdirectory("${RPEDALS_DIR}" pedals)
