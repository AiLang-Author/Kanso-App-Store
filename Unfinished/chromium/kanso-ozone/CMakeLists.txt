# Client module for Chromium, Chrome, and Electron.
# This tree is not part of the OS image. It does not compile app_server,
# the interface kit, or any other OS userspace. The browser links
# libkanso_ozone.so and the public kit headers below.
cmake_minimum_required(VERSION 3.16)
project(kanso_ozone LANGUAGES CXX)

set(KANSO_OS_DIR "$ENV{KANSO_OS_DIR}"
	CACHE PATH "Kanso OS checkout (KANSO_OS_DIR)")
if(NOT KANSO_OS_DIR)
	message(FATAL_ERROR "Set KANSO_OS_DIR to a Kanso OS checkout")
endif()
set(KANSO_SOURCE_DIR "${KANSO_OS_DIR}/src/kanso"
	CACHE PATH "Kanso source tree, used only for the public kit headers")

set(_kanso_ozone_isa
	-march=x86-64
	-mtune=generic
	-mno-sse3
	-mno-ssse3
	-mno-sse4.1
	-mno-sse4.2
	-mno-avx
	-mno-avx2
	-mno-avx512f
)
include(CheckCXXCompilerFlag)
check_cxx_compiler_flag("-mno-avx512f" KANSO_OZONE_NO_AVX512F)
if(NOT KANSO_OZONE_NO_AVX512F)
	list(REMOVE_ITEM _kanso_ozone_isa -mno-avx512f)
endif()

add_library(kanso_ozone SHARED
	kanso_ozone.cpp
	sse2_blit.cpp
	window_policy.cpp
	cursor_map.cpp
	frame_metrics.cpp
	work_area.cpp
	software_frame.cpp
	ui_translate.cpp
	host.cpp
	document.cpp
	client.cpp
)
target_include_directories(kanso_ozone PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
)
target_include_directories(kanso_ozone PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
)
target_compile_features(kanso_ozone PRIVATE cxx_std_17)
target_compile_options(kanso_ozone PRIVATE
	-Wall
	-Wno-multichar
	${_kanso_ozone_isa}
)
find_library(KANSO_LIBBE be PATHS /usr/lib REQUIRED)
find_library(KANSO_LIBKANSO kanso PATHS /usr/lib REQUIRED)
target_link_libraries(kanso_ozone PRIVATE
	${KANSO_LIBBE}
	${KANSO_LIBKANSO}
	pthread
)
set_target_properties(kanso_ozone PROPERTIES
	OUTPUT_NAME kanso_ozone
	BUILD_RPATH /usr/lib
	INSTALL_RPATH /usr/lib
)

add_executable(kanso_ozone_browser browser.cpp)
target_include_directories(kanso_ozone_browser PRIVATE
	${KANSO_SOURCE_DIR}/libs/include/flat
)
target_compile_features(kanso_ozone_browser PRIVATE cxx_std_17)
target_compile_options(kanso_ozone_browser PRIVATE
	-Wall
	-Wno-multichar
	${_kanso_ozone_isa}
)
target_link_libraries(kanso_ozone_browser PRIVATE
	kanso_ozone
	${KANSO_LIBBE}
	${KANSO_LIBKANSO}
	curl
	pthread
)
set_target_properties(kanso_ozone_browser PROPERTIES
	BUILD_RPATH "/usr/lib;${CMAKE_BINARY_DIR}"
	INSTALL_RPATH /usr/lib
)

enable_testing()
add_subdirectory(tests)
