cmake_minimum_required(VERSION 3.25)
project(DragonflyReverb VERSION 3.2.11 LANGUAGES C CXX)

# The four Dragonfly reverbs as VST3s for Kanso, without the DISTRHO Plugin Framework.
# The windows are in ../src. The engines come from DRAGONFLY_DIR unchanged.

foreach(_dir DRAGONFLY_DIR VST3_SDK_DIR KANSO_SRC KANSO_LIBS)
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

set(_src "${CMAKE_CURRENT_SOURCE_DIR}/../src")
set(_common "${DRAGONFLY_DIR}/common")
set(_engine "${_common}/kiss_fft/kiss_fft.c" "${_common}/kiss_fft/kiss_fftr.c")
foreach(_file allpass biquad comb delay delayline earlyref efilter nrev nrevb progenitor
		progenitor2 revbase slot strev utils zrev zrev2)
	list(APPEND _engine "${_common}/freeverb/${_file}.cpp")
endforeach()
# freeverb3 is older than C++17. The fast maths is upstream's choice too, and without
# it the sound is not quite the same.
add_library(freeverb3 STATIC ${_engine})
target_include_directories(freeverb3 PRIVATE "${_common}")
target_compile_definitions(freeverb3 PRIVATE LIBFV3_FLOAT)
set(_old -w $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++14>)
target_compile_options(freeverb3 PRIVATE ${_old} -ffast-math)

# One plug-in: the name of the bundle, its folder in ../src, its folder upstream.
function(add_reverb name model upstream)
	set(_plugin "${DRAGONFLY_DIR}/plugins/${upstream}")
	add_library(${name}_engine STATIC "${_plugin}/DSP.cpp")
	target_compile_options(${name}_engine PRIVATE ${_old} -ffast-math)
	# Apart from it, because fast maths takes out the check for bad samples.
	add_library(${name}_guard STATIC "${_src}/Reverb.cpp")
	target_compile_options(${name}_guard PRIVATE -Wall -Wextra -Wno-deprecated -std=gnu++14)
	smtg_add_vst3plugin(${name} "${_src}/Dragonfly.cpp" "${_src}/ReverbView.cpp"
		"${_src}/Graph.cpp" "${_plugin}/Artwork.cpp")
	foreach(_target ${name} ${name}_engine ${name}_guard)
		target_include_directories(${_target} PRIVATE "${_src}/${model}" "${_src}" "${_src}/shim")
		target_include_directories(${_target} SYSTEM PRIVATE "${_plugin}" "${_common}")
		target_compile_definitions(${_target} PRIVATE LIBFV3_FLOAT)
	endforeach()
	target_include_directories(${name} SYSTEM PRIVATE
		${KANSO_SRC}/libs/include
		${KANSO_SRC}/kits/support
		${KANSO_SRC}/kits/app
		${KANSO_SRC}/kits/interface
		${KANSO_SRC}/kits/storage
		${KANSO_SRC}/kits/shared
		${KANSO_SRC}/libs/libkanso)
	target_compile_definitions(${name} PRIVATE __HAIKU__ DRAGONFLY_VERSION="${PROJECT_VERSION}")
	# After the C library's own headers: this folder has a dirent.h and types of
	# its own. The sections let the linker leave out the pictures that are not used.
	target_compile_options(${name} PRIVATE -Wall -Wextra -Wno-multichar -fdata-sections
		"SHELL:-idirafter ${KANSO_SRC}/libs/include/flat")
	target_link_libraries(${name} PRIVATE ${name}_guard ${name}_engine freeverb3 sdk
		"${KANSO_LIBS}/libbe.so")
	target_link_options(${name} PRIVATE -Wl,--exclude-libs,ALL -Wl,--no-undefined -Wl,--gc-sections)
endfunction()

add_reverb(DragonflyHallReverb hall dragonfly-hall-reverb)
add_reverb(DragonflyRoomReverb room dragonfly-room-reverb)
add_reverb(DragonflyPlateReverb plate dragonfly-plate-reverb)
add_reverb(DragonflyEarlyReflections early dragonfly-early-reflections)
