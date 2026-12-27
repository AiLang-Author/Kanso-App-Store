cmake_minimum_required(VERSION 3.25)
project(ChowCentaur VERSION 1.4.0 LANGUAGES C CXX)

# ChowCentaur as a VST3 for Kanso, without JUCE. The sources are in ../src. The
# networks and the circuit solver come from CENTAUR_DIR and WDF_DIR.

foreach(_dir CENTAUR_DIR WDF_DIR VST3_SDK_DIR KANSO_SRC KANSO_LIBS)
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

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(_models "${CMAKE_CURRENT_BINARY_DIR}/generated/Models.h")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(_script "${CMAKE_CURRENT_SOURCE_DIR}/../tools/models.py")
add_custom_command(OUTPUT "${_models}"
	COMMAND "${Python3_EXECUTABLE}" "${_script}" "${CENTAUR_DIR}/GainStageTraining/models" "${_models}"
	DEPENDS "${_script}" VERBATIM)

set(_src "${CMAKE_CURRENT_SOURCE_DIR}/../src")
smtg_add_vst3plugin(ChowCentaur "${_src}/ChowCentaur.cpp" "${_src}/CentaurView.cpp" "${_models}")
target_include_directories(ChowCentaur PRIVATE "${_src}" "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_include_directories(ChowCentaur SYSTEM PRIVATE
	"${WDF_DIR}/include"
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/libs/libkanso)
target_compile_definitions(ChowCentaur PRIVATE __HAIKU__ CENTAUR_VERSION="${PROJECT_VERSION}")
# After the C library's own headers: this folder has a dirent.h and types of
# its own.
target_compile_options(ChowCentaur PRIVATE -Wall -Wextra -Wno-multichar
	"SHELL:-idirafter ${KANSO_SRC}/libs/include/flat")
target_link_libraries(ChowCentaur PRIVATE sdk "${KANSO_LIBS}/libbe.so")
target_link_options(ChowCentaur PRIVATE -Wl,--exclude-libs,ALL -Wl,--no-undefined)
