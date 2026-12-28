cmake_minimum_required(VERSION 3.25)
project(NoiseSuppression VERSION 1.22 LANGUAGES C CXX)

# Noise Suppression as a VST3 for Kanso, without JUCE. The window is in ../src, the
# engine and RNNoise come from SUPPRESS_DIR.

foreach(_dir SUPPRESS_DIR VST3_SDK_DIR KANSO_SRC KANSO_LIBS)
	if(NOT ${_dir})
		message(FATAL_ERROR "${_dir} is not set")
	endif()
endforeach()
if(NOT EXISTS "${VST3_SDK_DIR}/public.sdk/source/vst/hosting/module_haiku.cpp")
	message(FATAL_ERROR "VST3_SDK_DIR is not VST3-renku")
endif()

set(CMAKE_CXX_STANDARD 17)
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

# With the faster code for processors that have AVX2 or SSE 4.1. It is chosen at run time.
set(BUILD_RTCD ON)
add_subdirectory("${SUPPRESS_DIR}/external/rnnoise" rnnoise)

set(_src "${CMAKE_CURRENT_SOURCE_DIR}/../src")
set(_engine "${SUPPRESS_DIR}/src/common")
smtg_add_vst3plugin(NoiseSuppression "${_src}/Plugin.cpp" "${_src}/PanelView.cpp" "${_src}/Atomic.cpp"
	"${_engine}/src/RnNoiseCommonPlugin.cpp"
	"${VST3_SDK_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp")
# The engine keeps to itself how sure RNNoise is that it hears a voice. The window shows
# that, so the engine calls RNNoise through a function in Plugin.cpp.
set_source_files_properties("${_engine}/src/RnNoiseCommonPlugin.cpp" PROPERTIES
	COMPILE_DEFINITIONS "rnnoise_process_frame=WatchedProcessFrame")
target_include_directories(NoiseSuppression PRIVATE "${_src}")
target_include_directories(NoiseSuppression SYSTEM PRIVATE "${_engine}/include")
target_include_directories(NoiseSuppression SYSTEM PRIVATE
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/libs/libkanso)
target_compile_definitions(NoiseSuppression PRIVATE __HAIKU__ SUPPRESS_VERSION="${PROJECT_VERSION}")
# After the C library's own headers: this folder has a dirent.h and types of
# its own.
target_compile_options(NoiseSuppression PRIVATE -Wall -Wextra -Wno-multichar
	"SHELL:-idirafter ${KANSO_SRC}/libs/include/flat")
target_link_libraries(NoiseSuppression PRIVATE sdk RnNoise "${KANSO_LIBS}/libbe.so")
target_link_options(NoiseSuppression PRIVATE -Wl,--exclude-libs,ALL -Wl,--no-undefined)
