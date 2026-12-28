cmake_minimum_required(VERSION 3.25)
project(NeuralAmpModeler VERSION 0.8.2 LANGUAGES C CXX)

# Neural Amp Modeler as a VST3 for Kanso, without iPlug. The window and the way of the sound
# are in ../src, the parts of the amp come from NAM_DIR.
#
# With NAM_NO_WINDOW=ON it builds for the Linux of the build machine, without a window. The
# tests of the original can load that one.

foreach(_dir NAM_DIR VST3_SDK_DIR)
	if(NOT ${_dir})
		message(FATAL_ERROR "${_dir} is not set")
	endif()
endforeach()
option(NAM_NO_WINDOW "Build for the tests" OFF)
if(NOT NAM_NO_WINDOW AND NOT (KANSO_SRC AND KANSO_LIBS))
	message(FATAL_ERROR "KANSO_SRC and KANSO_LIBS are not set")
endif()
if(NOT EXISTS "${VST3_SDK_DIR}/public.sdk/source/vst/hosting/module_haiku.cpp")
	message(FATAL_ERROR "VST3_SDK_DIR is not VST3-renku")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

if(NOT NAM_NO_WINDOW)
	set(HAIKU ON CACHE BOOL "Contents/x86_64-haiku" FORCE)
endif()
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
set(_core "${NAM_DIR}/NeuralAmpModelerCore")
set(_tools "${NAM_DIR}/AudioDSPTools/dsp")
file(GLOB _core_sources "${_core}/NAM/*.cpp" "${_core}/NAM/wavenet/*.cpp")
set(_sources "${_src}/Plugin.cpp" "${_src}/Rig.cpp"
	"${NAM_DIR}/NeuralAmpModeler/ToneStack.cpp"
	"${_tools}/dsp.cpp" "${_tools}/NoiseGate.cpp" "${_tools}/RecursiveLinearFilter.cpp"
	${_core_sources}
	"${VST3_SDK_DIR}/public.sdk/source/vst/vstsinglecomponenteffect.cpp")
if(NOT NAM_NO_WINDOW)
	list(APPEND _sources "${_src}/AmpView.cpp")
endif()
smtg_add_vst3plugin(NeuralAmpModeler ${_sources})
target_include_directories(NeuralAmpModeler PRIVATE "${_src}")
target_include_directories(NeuralAmpModeler SYSTEM PRIVATE "${NAM_DIR}/NeuralAmpModeler"
	"${_core}" "${_core}/Dependencies/nlohmann" "${NAM_DIR}/eigen")
# The faster code for the captures of the second generation.
target_compile_definitions(NeuralAmpModeler PRIVATE NAM_ENABLE_A2_FAST
	NAM_PORT_VERSION="${PROJECT_VERSION}")
target_compile_options(NeuralAmpModeler PRIVATE -Wall -Wextra)
target_link_libraries(NeuralAmpModeler PRIVATE sdk)
target_link_options(NeuralAmpModeler PRIVATE -Wl,--exclude-libs,ALL -Wl,--no-undefined)

if(NAM_NO_WINDOW)
	target_compile_definitions(NeuralAmpModeler PRIVATE NAM_NO_WINDOW)
	return()
endif()
target_include_directories(NeuralAmpModeler SYSTEM PRIVATE
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/libs/libkanso)
target_compile_definitions(NeuralAmpModeler PRIVATE __HAIKU__)
# After the C library's own headers: this folder has a dirent.h and types of
# its own.
target_compile_options(NeuralAmpModeler PRIVATE -Wno-multichar
	"SHELL:-idirafter ${KANSO_SRC}/libs/include/flat")
target_link_libraries(NeuralAmpModeler PRIVATE "${KANSO_LIBS}/libbe.so"
	"${KANSO_LIBS}/libtracker.so")
