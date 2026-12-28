cmake_minimum_required(VERSION 3.25)
project(ZLEqualizer VERSION 1.4.2 LANGUAGES C CXX)

# ZL Equalizer as a VST3 for Kanso, without JUCE. The window is in ../src. The engine comes
# from ZL_EQUALIZER_DIR unchanged, with Highway and the FFT it uses.

foreach(_dir ZL_EQUALIZER_DIR HIGHWAY_DIR FFT_DIR VST3_SDK_DIR KANSO_SRC KANSO_LIBS)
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

set(_src "${CMAKE_CURRENT_SOURCE_DIR}/../src")
set(_zl "${ZL_EQUALIZER_DIR}/source")
file(GLOB_RECURSE _dsp CONFIGURE_DEPENDS "${_zl}/dsp/*.cpp")

# What upstream compiles with, for SSE2, which every machine of Kanso has.
add_library(engine STATIC "${_src}/Settings.cpp" "${_src}/Equalizer.cpp" "${_src}/Graph.cpp"
	"${_zl}/zlp/controller.cpp" ${_dsp} "${HIGHWAY_DIR}/hwy/aligned_allocator.cc"
	"${HIGHWAY_DIR}/hwy/abort.cc" "${HIGHWAY_DIR}/hwy/per_target.cc"
	"${HIGHWAY_DIR}/hwy/targets.cc")
target_include_directories(engine PRIVATE "${_src}")
target_include_directories(engine SYSTEM PRIVATE "${_src}/shim" "${_zl}" "${HIGHWAY_DIR}"
	"${FFT_DIR}/src")
target_compile_definitions(engine PRIVATE HWY_COMPILE_ONLY_STATIC ZL_EQ_BAND_NUM=24)
# Upstream gets <cmath> through JUCE. The last three are for pragmas and attributes of Clang in upstream's headers.
target_compile_options(engine PRIVATE -O3 -ffp-contract=fast -fno-signed-zeros
	-freciprocal-math -include cmath -Wall -Wno-pragmas -Wno-attributes -Wno-unknown-pragmas)

smtg_add_vst3plugin(ZLEqualizer "${_src}/Plugin.cpp" "${_src}/Controller.cpp"
	"${_src}/EqView.cpp")
target_include_directories(ZLEqualizer PRIVATE "${_src}")
target_include_directories(ZLEqualizer SYSTEM PRIVATE
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/libs/libkanso)
target_compile_definitions(ZLEqualizer PRIVATE __HAIKU__
	ZL_EQUALIZER_VERSION="${PROJECT_VERSION}")
# After the C library's own headers: this folder has a dirent.h and types of its own.
target_compile_options(ZLEqualizer PRIVATE -Wall -Wextra -Wno-multichar
	"SHELL:-idirafter ${KANSO_SRC}/libs/include/flat")
target_link_libraries(ZLEqualizer PRIVATE engine sdk "${KANSO_LIBS}/libbe.so")
target_link_options(ZLEqualizer PRIVATE -Wl,--exclude-libs,ALL -Wl,--no-undefined
	-Wl,--gc-sections)
