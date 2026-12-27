cmake_minimum_required(VERSION 3.25)
project(big-bubble-muff-host LANGUAGES C CXX)

# Big Bubble Muff is a fuzz pedal as a VST3. Upstream paints with Cairo and embeds
# an X11 window. This host forces the Haiku SDK layout (Contents/x86_64-haiku)
# and a BView. The Cairo canvas stays; the view blits that surface.

if(NOT BBM_DIR)
	message(FATAL_ERROR "BBM_DIR is not set")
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
if(NOT EXISTS "${BBM_DIR}/src/ui/bbmview.h")
	message(FATAL_ERROR "BBM_DIR is not a Big-Bubble-Muff-VST3 checkout")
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
# Upstream downloads the SDK. This is the one it gets instead.
set(FETCHCONTENT_SOURCE_DIR_VST3SDK "${VST3_SDK_DIR}" CACHE PATH "" FORCE)
set(_view
	"${CMAKE_CURRENT_SOURCE_DIR}/../../../System-Libraries/audio-plugins/plugview")
include_directories(BEFORE SYSTEM "${_view}" "${_view}/hooks")

include_directories(BEFORE SYSTEM
	${KANSO_SRC}/libs/include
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
# After the C library's own headers: this folder has a dirent.h with another
# layout, and the presets are listed with readdir().
add_compile_options("SHELL:-idirafter ${KANSO_SRC}/libs/include/flat")
# __linux__ is also defined on this host, and fplatform.h tests it before
# __HAIKU__, so SMTG_OS_HAIKU stays 0. BBM_HAIKU_VIEW is the switch
# plugview.h uses to pick the BView canvas.
add_compile_definitions(__HAIKU__ BBM_HAIKU_VIEW)

function(bbm_import name path kind)
	if(NOT EXISTS "${path}")
		message(FATAL_ERROR "Big Bubble Muff: missing ${kind} library ${path}")
	endif()
	if(NOT TARGET ${name})
		add_library(${name} ${kind} IMPORTED GLOBAL)
		set_target_properties(${name} PROPERTIES IMPORTED_LOCATION "${path}")
	endif()
endfunction()
bbm_import(be ${KANSO_LIBS}/libbe.so SHARED)

add_subdirectory("${BBM_DIR}" muff)
target_sources(bbm_ui PRIVATE "${_view}/platform/haikuplugview.cpp")
target_link_libraries(bbm_ui PUBLIC be)
