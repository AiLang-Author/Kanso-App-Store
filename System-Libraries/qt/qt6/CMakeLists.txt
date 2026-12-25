# Qt 6 for Kanso.
#
# qtbase itself is upstream 6.10.3 with no Haiku patch. The Linux kernel
# already has the filesystem watcher, shm_open, ifaddrs, resolver, and
# locale pieces that qt6_base-6.10.3.patchset (1109 lines) exists to
# supply on Haiku. build-qtbase.sh configures that stock tree.
#
# What lives here is the window side, vendored from
# threedeyes/qt6-haikuplugins 1d255f2 so it is not a second download at
# build time. libqhaiku.so is the platform plugin. It opens BWindow and
# BView on the Kanso app server. libqhaikustyle.so and the HVIF loader
# sit beside it. Two Qt 6.10 signature fixes are already applied in
# these sources (font fallbacks, dial pixmap cache).

cmake_minimum_required(VERSION 3.16)
project(kanso-qt6 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# SSE2 is the ceiling. A later -march=haswell must not appear on these targets.
add_compile_options(
	-march=x86-64
	-mtune=generic
	-msse2
	-mno-sse3
	-mno-ssse3
	-mno-sse4.1
	-mno-sse4.2
	-mno-sse4a
	-mno-avx
	-mno-avx2
	-mno-avx512f
	-mno-aes
	-mno-pclmul
	-mno-f16c
	-mno-fma
	-mno-bmi
	-mno-bmi2
	-mno-xop
	-mno-sha
	-mno-rdrnd
	-mno-rdseed)

if(NOT KANSO_SRC)
	set(KANSO_SRC "$ENV{KANSO_OS_DIR}/src/kanso")
endif()
if(NOT KANSO_BUILD)
	set(KANSO_BUILD "$ENV{KANSO_OS_DIR}/build")
endif()

find_package(Qt6 REQUIRED COMPONENTS
	Core Gui Widgets
	CorePrivate GuiPrivate WidgetsPrivate)
find_package(Freetype REQUIRED)
find_package(Fontconfig REQUIRED)
find_package(OpenGL REQUIRED)

set(KANSO_FLAT "${KANSO_SRC}/libs/include/flat")
set(KANSO_KITS
	"${KANSO_SRC}/kits/support"
	"${KANSO_SRC}/kits/app"
	"${KANSO_SRC}/kits/interface"
	"${KANSO_SRC}/kits/storage"
	"${KANSO_SRC}/kits/locale"
	"${KANSO_SRC}/kits/textencoding"
	"${KANSO_SRC}/kits/shared"
	"${KANSO_SRC}/kits/translation"
	"${KANSO_SRC}/kits/tracker"
	"${KANSO_SRC}/kits/network"
	"${KANSO_SRC}/kits/media"
	"${KANSO_SRC}/libs/libkanso")
set(KANSO_LIB_DIRS
	"${KANSO_BUILD}/kanso-lib"
	"${KANSO_BUILD}/src/kanso/libs/libkanso")

function(kanso_qt6_be target)
	target_include_directories(${target} PRIVATE
		"${KANSO_SRC}/libs/include"
		"${KANSO_FLAT}"
		${KANSO_KITS}
		"${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/simplecrypt")
	target_compile_options(${target} PRIVATE -Wno-multichar)
	target_link_directories(${target} PRIVATE ${KANSO_LIB_DIRS})
	target_link_libraries(${target} PRIVATE be tracker kanso)
	set_target_properties(${target} PROPERTIES
		BUILD_RPATH "${KANSO_BUILD}/kanso-lib;${KANSO_BUILD}/src/kanso/libs/libkanso")
endfunction()

set(PLATFORM_SOURCES
	platform/main.cpp
	platform/qhaikuapplication.cpp
	platform/qhaikubackingstore.cpp
	platform/qhaikuclipboard.cpp
	platform/qhaikucursor.cpp
	platform/qhaikuglcontext.cpp
	platform/qhaikuintegration.cpp
	platform/qhaikunativeinterface.cpp
	platform/qhaikuoffscreensurface.cpp
	platform/qhaikuplatformdialoghelpers.cpp
	platform/qhaikuplatformfontdatabase.cpp
	platform/qhaikuscreen.cpp
	platform/qhaikuservices.cpp
	platform/qhaikusystemlocale.cpp
	platform/qhaikusystemtrayicon.cpp
	platform/qhaikutheme.cpp
	platform/qhaikuview.cpp
	platform/qhaikuwindow.cpp
	3rdparty/simplecrypt/simplecrypt.cpp)

add_library(qhaiku MODULE ${PLATFORM_SOURCES})
set_target_properties(qhaiku PROPERTIES
	OUTPUT_NAME qhaiku)
target_include_directories(qhaiku PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/platform")
target_link_libraries(qhaiku PRIVATE
	Qt6::Core
	Qt6::Gui
	Qt6::Widgets
	Qt6::CorePrivate
	Qt6::GuiPrivate
	Qt6::WidgetsPrivate
	Freetype::Freetype
	Fontconfig::Fontconfig
	OpenGL::GL)
kanso_qt6_be(qhaiku)

set(STYLE_SOURCES
	style/plugin.cpp
	style/qhaikustyle.cpp
	style/helper/qstylehelper.cpp)
add_library(qhaikustyle MODULE ${STYLE_SOURCES})
set_target_properties(qhaikustyle PROPERTIES
	OUTPUT_NAME qhaikustyle)
target_include_directories(qhaikustyle PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}/style"
	"${CMAKE_CURRENT_SOURCE_DIR}/style/helper"
	"${CMAKE_CURRENT_SOURCE_DIR}/platform")
target_link_libraries(qhaikustyle PRIVATE
	Qt6::Core
	Qt6::Gui
	Qt6::Widgets
	Qt6::CorePrivate
	Qt6::GuiPrivate
	Qt6::WidgetsPrivate)
kanso_qt6_be(qhaikustyle)

install(TARGETS qhaiku
	LIBRARY DESTINATION plugins/platforms)
install(TARGETS qhaikustyle
	LIBRARY DESTINATION plugins/styles)
