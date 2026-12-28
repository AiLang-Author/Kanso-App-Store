cmake_minimum_required(VERSION 3.25)
project(Dexed VERSION 1.1.1 LANGUAGES C CXX)

# Dexed as a VST3 for Kanso, without JUCE. The window is in ../src. The engine comes from
# DEXED_DIR unchanged, and TUNING_DIR is the library for scales.

foreach(_dir DEXED_DIR TUNING_DIR VST3_SDK_DIR KANSO_SRC KANSO_LIBS)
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
set(_dexed "${DEXED_DIR}/source")

# The voices that are inside the plug-in.
set(_made "${CMAKE_BINARY_DIR}/made")
file(MAKE_DIRECTORY "${_made}")
find_program(PYTHON python3 REQUIRED)
execute_process(COMMAND "${PYTHON}" -I "${_tools}/banks.py"
	"${DEXED_DIR}/assets/builtin_pgm.zip" "${_made}/Banks.h" COMMAND_ERROR_IS_FATAL ANY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_tools}/banks.py")

file(GLOB _msfa CONFIGURE_DEPENDS "${_dexed}/msfa/*.cc")
add_library(upstream STATIC ${_msfa} "${_dexed}/msfa/porta.cpp"
	"${_dexed}/engine/EngineMkI.cpp" "${_dexed}/engine/EngineOpl.cpp"
	"${_dexed}/PluginFx.cpp")
# The first ones hide files of the same name in the later ones.
target_include_directories(upstream SYSTEM PUBLIC "${_src}/shim" "${_src}/shim/here"
	"${_dexed}" "${_dexed}/msfa" "${TUNING_DIR}/include")
# The filter asks for the whole plug-in of upstream, and uses nothing of it. Its phases
# run over on purpose.
target_compile_definitions(upstream PRIVATE PLUGINPROCESSOR_H_INCLUDED)
target_compile_options(upstream PRIVATE -O3 -fwrapv -w)

add_library(engine STATIC "${_src}/Settings.cpp" "${_src}/Voice.cpp" "${_src}/Synth.cpp")
target_include_directories(engine PRIVATE "${_src}" "${_made}")
target_link_libraries(engine PUBLIC upstream)
target_compile_options(engine PRIVATE -O3 -Wall -Wextra)

smtg_add_vst3plugin(Dexed "${_src}/Plugin.cpp" "${_src}/Controller.cpp"
	"${_src}/State.cpp" "${_src}/DexedView.cpp")
target_include_directories(Dexed PRIVATE "${_src}")
target_include_directories(Dexed SYSTEM PRIVATE
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/libs/libkanso)
target_compile_definitions(Dexed PRIVATE __HAIKU__
	DEXED_PORT_VERSION="${PROJECT_VERSION}")
# After the C library's own headers: this folder has a dirent.h and types of its own.
target_compile_options(Dexed PRIVATE -Wall -Wextra -Wno-multichar
	"SHELL:-idirafter ${KANSO_SRC}/libs/include/flat")
target_link_libraries(Dexed PRIVATE engine sdk
	"${KANSO_LIBS}/libbe.so" "${KANSO_LIBS}/libtracker.so")
target_link_options(Dexed PRIVATE -Wl,--exclude-libs,ALL -Wl,--no-undefined
	-Wl,--gc-sections)
