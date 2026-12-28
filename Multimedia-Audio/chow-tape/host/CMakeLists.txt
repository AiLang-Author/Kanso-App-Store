cmake_minimum_required(VERSION 3.25)
project(ChowTapeModel VERSION 2.11.4 LANGUAGES C CXX)

# CHOW Tape as a VST3 for Kanso, without JUCE. CHOW_TAPE_DIR has the original, for its
# presets and its neural networks.

foreach(_dir CHOW_TAPE_DIR VST3_SDK_DIR KANSO_SRC KANSO_LIBS)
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
set(_tools "${CMAKE_CURRENT_SOURCE_DIR}/../tools")
set(_plugin "${CHOW_TAPE_DIR}/Plugin")
find_package(Python3 REQUIRED COMPONENTS Interpreter)
file(GLOB_RECURSE _presets CONFIGURE_DEPENDS "${_plugin}/Source/Presets/*.chowpreset")
file(GLOB _models CONFIGURE_DEPENDS "${_plugin}/Source/Processors/Hysteresis/STN_Models/*.json")
add_custom_command(OUTPUT Presets.cpp
	COMMAND Python3::Interpreter "${_tools}/presets.py" "${_plugin}/Source/Presets"
		"${_src}/Settings.h" Presets.cpp
	DEPENDS "${_tools}/presets.py" "${_src}/Settings.h" ${_presets} VERBATIM)
add_custom_command(OUTPUT Networks.cpp
	COMMAND Python3::Interpreter "${_tools}/models.py" "${_plugin}/Source/Processors/Hysteresis/STN_Models" Networks.cpp
	DEPENDS "${_tools}/models.py" ${_models} VERBATIM)

smtg_add_vst3plugin(ChowTapeModel "${_src}/ChowTape.cpp" "${_src}/Controller.cpp"
	"${_src}/TapeView.cpp" "${_src}/Tape.cpp" "${_src}/Magnet.cpp" "${_src}/Parts.cpp"
	Presets.cpp Networks.cpp)
target_include_directories(ChowTapeModel PRIVATE "${_src}")
target_include_directories(ChowTapeModel SYSTEM PRIVATE
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/libs/libkanso)
target_compile_definitions(ChowTapeModel PRIVATE __HAIKU__
	CHOW_TAPE_VERSION="${PROJECT_VERSION}")
# After the C library's own headers: this folder has a dirent.h and types of its own.
target_compile_options(ChowTapeModel PRIVATE -Wall -Wextra -Wno-multichar
	"SHELL:-idirafter ${KANSO_SRC}/libs/include/flat")
target_link_libraries(ChowTapeModel PRIVATE sdk "${KANSO_LIBS}/libbe.so")
target_link_options(ChowTapeModel PRIVATE -Wl,--exclude-libs,ALL -Wl,--no-undefined
	-Wl,--gc-sections)
