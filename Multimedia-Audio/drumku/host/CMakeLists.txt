cmake_minimum_required(VERSION 3.25)
project(drumku-host LANGUAGES C CXX)

# DRUMku's plug-in is a native Haiku BView. The Deskbar app is built only
# when HAIKU is set. This host is Linux; the kits are Kanso's.

if(NOT DRUMKU_DIR)
	message(FATAL_ERROR "DRUMKU_DIR is not set")
endif()
if(NOT VST3_SDK_DIR)
	message(FATAL_ERROR "VST3_SDK_DIR is not set")
endif()
if(NOT KANSO_SRC OR NOT KANSO_BUILD)
	message(FATAL_ERROR "KANSO_SRC and KANSO_BUILD are required")
endif()
if(NOT EXISTS "${DRUMKU_DIR}/source/drumview.cpp")
	message(FATAL_ERROR "DRUMKU_DIR is not a DRUMku checkout")
endif()

set(_drum_cmake "${DRUMKU_DIR}/CMakeLists.txt")
file(READ "${_drum_cmake}" _drum_text)
if(_drum_text MATCHES "HOSTING_EXAMPLES ON")
	execute_process(
		COMMAND patch -p1 --forward
			--input=${CMAKE_CURRENT_SOURCE_DIR}/../patches/no-hosting-examples.patch
		WORKING_DIRECTORY "${DRUMKU_DIR}"
		RESULT_VARIABLE _drum_patch)
	if(NOT _drum_patch EQUAL 0)
		message(FATAL_ERROR "DRUMku hosting-examples patch failed (${_drum_patch})")
	endif()
endif()

set(HAIKU ON CACHE BOOL "Kasen loads Contents/x86_64-haiku" FORCE)
set(SMTG_CREATE_MODULE_INFO OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
set(VST3_SDK_DIR "${VST3_SDK_DIR}" CACHE PATH "" FORCE)

set(_mk_backend
	"${VST3_SDK_DIR}/../haiku/jdbackend/backend/mediakit/mediakit_backend.cpp")
if(NOT EXISTS "${_mk_backend}")
	message(FATAL_ERROR "DRUMku: missing ${_mk_backend}")
endif()
file(READ "${_mk_backend}" _mk_text)
if(NOT _mk_text MATCHES "mk_rt_start")
	execute_process(
		COMMAND patch -p1 --forward
			--input=${CMAKE_CURRENT_SOURCE_DIR}/../../namku/patches/jdbackend-gettid.patch
		WORKING_DIRECTORY "${VST3_SDK_DIR}/.."
		RESULT_VARIABLE _mk_patch)
	if(NOT _mk_patch EQUAL 0)
		message(FATAL_ERROR "DRUMku: jdbackend gettid patch failed (${_mk_patch})")
	endif()
endif()

include_directories(BEFORE
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/libs/include/flat
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/locale
	${KANSO_SRC}/kits/textencoding
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/kits/translation
	${KANSO_SRC}/kits/tracker
	${KANSO_SRC}/kits/network
	${KANSO_SRC}/kits/media
	${KANSO_SRC}/libs/libkanso
)
add_compile_options(-Wno-multichar -fPIC)
add_compile_definitions(__HAIKU__)

function(drumku_import name path kind)
	if(NOT EXISTS "${path}")
		message(FATAL_ERROR "DRUMku: missing ${kind} library ${path}")
	endif()
	if(NOT TARGET ${name})
		add_library(${name} ${kind} IMPORTED GLOBAL)
		set_target_properties(${name} PROPERTIES IMPORTED_LOCATION "${path}")
	endif()
endfunction()
drumku_import(be ${KANSO_BUILD}/kanso-lib/libbe.so SHARED)
drumku_import(tracker ${KANSO_BUILD}/kanso-lib/libtracker.so SHARED)
drumku_import(translation ${KANSO_BUILD}/kanso-lib/libtranslation.so SHARED)
drumku_import(media ${KANSO_BUILD}/src/kanso/kits/media/libkanso_media.a STATIC)
drumku_import(midi2 ${KANSO_BUILD}/src/kanso/kits/midi/libkanso_midi.a STATIC)

file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/toolshim")
file(CREATE_LINK "${KANSO_BUILD}/kanso-rc" "${CMAKE_BINARY_DIR}/toolshim/rc"
	SYMBOLIC COPY_ON_ERROR)
file(CREATE_LINK "${CMAKE_CURRENT_SOURCE_DIR}/tools/xres"
	"${CMAKE_BINARY_DIR}/toolshim/xres" SYMBOLIC COPY_ON_ERROR)
file(CREATE_LINK "${CMAKE_CURRENT_SOURCE_DIR}/tools/mimeset"
	"${CMAKE_BINARY_DIR}/toolshim/mimeset" SYMBOLIC COPY_ON_ERROR)

add_subdirectory("${DRUMKU_DIR}" drumku)

if(TARGET moduleinfotool)
	target_link_libraries(moduleinfotool PRIVATE
		${KANSO_BUILD}/src/kanso/libs/libkanso/libkanso.so
		${KANSO_BUILD}/kanso-lib/libbe.so)
endif()

find_library(DRUMKU_ASOUND asound)
if(NOT DRUMKU_ASOUND)
	message(FATAL_ERROR "DRUMku: libasound not found")
endif()
if(TARGET jdbackend)
	target_link_libraries(jdbackend PUBLIC
		${KANSO_BUILD}/kanso-lib/libkanso_media_plugin.so
		${DRUMKU_ASOUND}
		${KANSO_BUILD}/src/kanso/kits/locale/libkanso_locale.a)
endif()

if(TARGET DRUMkuApp)
	target_link_libraries(DRUMkuApp PRIVATE
		${KANSO_BUILD}/kanso-lib/libkanso_media_plugin.so
		${DRUMKU_ASOUND}
		${KANSO_BUILD}/src/kanso/kits/interface/libkanso_interface.a
		${KANSO_BUILD}/src/kanso/kits/shared/libkanso_shared.a
		${KANSO_BUILD}/kanso-lib/libtranslation.so
		${KANSO_BUILD}/src/kanso/libs/icon/libkanso_icon.a
		${KANSO_BUILD}/src/kanso/libs/agg/libkanso_agg.a
		${KANSO_BUILD}/src/kanso/kits/locale/libkanso_locale.a
		${KANSO_BUILD}/src/kanso/kits/app/libkanso_app.a
		${KANSO_BUILD}/src/kanso/kits/storage/libkanso_storage.a
		${KANSO_BUILD}/src/kanso/kits/support/libkanso_support.a
		icui18n icuuc icudata
		${KANSO_BUILD}/src/kanso/libs/libkanso/libkanso.so)
endif()
