cmake_minimum_required(VERSION 3.25)
project(SurgeXT VERSION 1.4.2 LANGUAGES C CXX)

# Surge XT as a VST3 for Kanso, without JUCE. The window is in ../src. The engine comes from
# SURGE_DIR unchanged.

foreach(_dir SURGE_DIR VST3_SDK_DIR KANSO_SRC KANSO_LIBS)
	if(NOT ${_dir})
		message(FATAL_ERROR "${_dir} is not set")
	endif()
endforeach()
if(NOT EXISTS "${VST3_SDK_DIR}/public.sdk/source/vst/hosting/module_haiku.cpp")
	message(FATAL_ERROR "VST3_SDK_DIR is not VST3-renku")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

set(HAIKU ON CACHE BOOL "Contents/x86_64-haiku" FORCE)
set(SMTG_CREATE_MODULE_INFO OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)

add_subdirectory("${VST3_SDK_DIR}" vst3sdk)
# The helpers of the SDK read these here, and set them only for themselves.
set(public_sdk_SOURCE_DIR "${VST3_SDK_DIR}/public.sdk")
set(pluginterfaces_SOURCE_DIR "${VST3_SDK_DIR}/pluginterfaces")

include("${CMAKE_CURRENT_LIST_DIR}/engine.cmake")

set(_src "${CMAKE_CURRENT_SOURCE_DIR}/../src")
smtg_add_vst3plugin(SurgeXT "${_src}/Plugin.cpp" "${_src}/Synth.cpp"
	"${_src}/SurgeView.cpp"
	"${VST3_SDK_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp")
target_include_directories(SurgeXT PRIVATE "${_src}")
target_include_directories(SurgeXT SYSTEM PRIVATE
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/libs/libkanso)
target_compile_definitions(SurgeXT PRIVATE __HAIKU__
	SURGE_PORT_VERSION="${PROJECT_VERSION}")
# After the C library's own headers: this folder has a dirent.h and types of its own.
target_compile_options(SurgeXT PRIVATE -Wall -Wextra -Wno-multichar
	"SHELL:-idirafter ${KANSO_SRC}/libs/include/flat")
target_link_libraries(SurgeXT PRIVATE surge::surge-common sdk
	"${KANSO_LIBS}/libbe.so" "${KANSO_LIBS}/libtracker.so")
target_link_options(SurgeXT PRIVATE -Wl,--exclude-libs,ALL -Wl,--no-undefined
	-Wl,--gc-sections)
