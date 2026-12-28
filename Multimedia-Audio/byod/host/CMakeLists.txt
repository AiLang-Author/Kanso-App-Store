cmake_minimum_required(VERSION 3.25)
project(BYOD VERSION 1.3.1 LANGUAGES C CXX)

# BYOD as a VST3 for Kanso. The window is in ../src. The pedals come from BYOD_DIR through
# tools/strip.py, and use the parts of JUCE that have nothing to do with windows: src/shim
# stands in for the others.

foreach(_dir BYOD_DIR VST3_SDK_DIR KANSO_SRC KANSO_LIBS)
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
set(_modules "${BYOD_DIR}/modules")
set(_chow "${_modules}/chowdsp_utils/modules")

# Upstream's pedals, and the files that are inside the plug-in. Before the lists of files
# below.
set(_byod "${CMAKE_BINARY_DIR}/byod")
file(MAKE_DIRECTORY "${_byod}/data")
file(GLOB _data "${BYOD_DIR}/res/amp_irs/*.wav" "${BYOD_DIR}/res/lofi_irs/*.wav"
	"${BYOD_DIR}/res/guitar_ml_models/*.json" "${BYOD_DIR}/res/guitar_ml_models/centaur/*"
	"${BYOD_DIR}/res/presets/*.chowpreset" "${BYOD_DIR}/res/schematics/*")
find_program(PYTHON python3 REQUIRED)
execute_process(COMMAND "${PYTHON}" -I "${_tools}/strip.py" "${BYOD_DIR}" "${_byod}"
	COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${PYTHON}" -I "${_tools}/bindata.py" "${_byod}/data" ${_data}
	COMMAND_ERROR_IS_FATAL ANY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_tools}/strip.py"
	"${_tools}/bindata.py")

add_library(upstream INTERFACE)
# The first ones hide files of the same name in the later ones.
target_include_directories(upstream SYSTEM INTERFACE "${_src}/shim" "${_byod}"
	"${_src}/shim/processors" "${_byod}/data" "${_modules}/JUCE/modules"
	"${_chow}/common" "${_chow}/dsp" "${_chow}/plugin" "${_chow}/music"
	"${_modules}/chowdsp_wdf/include" "${_modules}/RTNeural"
	"${_modules}/RTNeural/modules/xsimd/include"
	"${_modules}/magic_enum/include/magic_enum" "${_modules}/magic_enum/include"
	"${_modules}/ea_variant" "${_modules}/sst-cpputils/include"
	"${_modules}/math_approx/include")
target_compile_definitions(upstream INTERFACE NDEBUG=1
	JucePlugin_VersionString="${PROJECT_VERSION}")
target_compile_options(upstream INTERFACE -O3 -ffunction-sections -fdata-sections)

# JUCE and ChowDSP's modules. Their .cpp files take in all others of the module.
set(_juce)
foreach(_name core events data_structures audio_basics audio_formats dsp)
	list(APPEND _juce "${_modules}/JUCE/modules/juce_${_name}/juce_${_name}.cpp")
endforeach()
set(_chowdsp)
foreach(_name common/chowdsp_core common/chowdsp_data_structures common/chowdsp_json
	common/chowdsp_listeners common/chowdsp_logging common/chowdsp_reflection
	common/chowdsp_serialization common/chowdsp_units dsp/chowdsp_buffers
	dsp/chowdsp_dsp_data_structures dsp/chowdsp_dsp_utils dsp/chowdsp_eq
	dsp/chowdsp_filters dsp/chowdsp_math dsp/chowdsp_simd dsp/chowdsp_sources
	dsp/chowdsp_waveshapers dsp/chowdsp_reverb dsp/chowdsp_compressor
	music/chowdsp_rhythm plugin/chowdsp_parameters plugin/chowdsp_plugin_utils
	plugin/chowdsp_presets plugin/chowdsp_version)
	file(GLOB _files "${_chow}/${_name}/chowdsp_*.cpp")
	list(APPEND _chowdsp ${_files})
endforeach()
add_library(modules STATIC ${_juce} ${_chowdsp} "${_src}/shim/shim.cpp"
	"${_byod}/data/BinaryData.cpp")
target_link_libraries(modules PRIVATE upstream)
target_compile_options(modules PRIVATE -w -include Settings.h)

# The neural pedals exist twice, and the machine's processor decides which one runs.
set(_neural "${_byod}/processors/drive/neural_utils/RNNAccelerated.cpp"
	"${_byod}/processors/other/poly_octave/PolyOctaveV2FilterBankImpl.cpp")
foreach(_kind sse avx)
	add_library(neural_${_kind} STATIC ${_neural})
	target_link_libraries(neural_${_kind} PRIVATE upstream)
	target_compile_options(neural_${_kind} PRIVATE -w)
	target_compile_definitions(neural_${_kind} PRIVATE RTNEURAL_USE_XSIMD=1
		_USE_MATH_DEFINES=1)
endforeach()
target_compile_definitions(neural_sse PRIVATE BYOD_COMPILING_WITH_AVX=0
	RTNEURAL_DEFAULT_ALIGNMENT=16 RTNEURAL_NAMESPACE=RTNeural_sse_arm)
target_compile_definitions(neural_avx PRIVATE BYOD_COMPILING_WITH_AVX=1
	RTNEURAL_DEFAULT_ALIGNMENT=32 RTNEURAL_NAMESPACE=RTNeural_avx)
target_compile_options(neural_avx PRIVATE -mavx -mfma)

# The pedals, the chain and the presets.
file(GLOB_RECURSE _pedals "${_byod}/processors/*.cpp" "${_byod}/state/*.cpp")
list(REMOVE_ITEM _pedals ${_neural})
list(FILTER _pedals EXCLUDE REGEX "/(PresetsServer[^/]*|PresetDiscovery)\\.cpp$")
add_library(pedals STATIC ${_pedals})
target_link_libraries(pedals PRIVATE upstream)
target_compile_options(pedals PRIVATE -w)
target_precompile_headers(pedals PRIVATE "${_src}/shim/All.h")

add_library(board STATIC "${_src}/Board.cpp" "${_src}/Desk.cpp")
target_link_libraries(board PRIVATE upstream)
target_include_directories(board PRIVATE "${_src}")
target_compile_options(board PRIVATE -Wall -include All.h)

smtg_add_vst3plugin(BYOD "${_src}/Plugin.cpp" "${_src}/Controller.cpp"
	"${_src}/BoardView.cpp" "${_src}/Layout.cpp")
target_include_directories(BYOD PRIVATE "${_src}")
target_include_directories(BYOD SYSTEM PRIVATE
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/libs/libkanso)
target_compile_definitions(BYOD PRIVATE __HAIKU__ BYOD_VERSION="${PROJECT_VERSION}")
# After the C library's own headers: this folder has a dirent.h and types of its own.
target_compile_options(BYOD PRIVATE -Wall -Wextra -Wno-multichar
	"SHELL:-idirafter ${KANSO_SRC}/libs/include/flat")
target_link_libraries(BYOD PRIVATE board pedals neural_avx neural_sse modules sdk
	"${KANSO_LIBS}/libbe.so" "${KANSO_LIBS}/libtracker.so"
	"${KANSO_LIBS}/libkanso.so" dl rt pthread)
target_link_options(BYOD PRIVATE -Wl,--exclude-libs,ALL -Wl,--no-undefined
	-Wl,--gc-sections)
