# The engine of Surge XT, unchanged, as the target surge::surge-common. Upstream's own
# top file also asks for JUCE and for its window, so this one stands in for it.
set(SURGE_SOURCE_DIR "${SURGE_DIR}")
set(SURGE_COMPILE_BLOCK_SIZE 32)
set(SURGE_SKIP_ODDSOUND_MTS TRUE)
set(SURGE_RELIABLE_VERSION_INFO OFF CACHE BOOL "" FORCE)
# Many of the sounds have small programs in Lua. The slower one of the two needs no
# assembler for the machine that builds.
set(SURGE_LUA_IMPL "puc" CACHE STRING "" FORCE)
set(CMAKE_PROJECT_VERSION_MAJOR 1)
set(CMAKE_PROJECT_VERSION_MINOR 4)
set(CMAKE_PROJECT_VERSION_PATCH 2)
set(SURGE_VERSION "1.4.2")

list(APPEND CMAKE_MODULE_PATH "${SURGE_DIR}/src/cmake" "${SURGE_DIR}/cmake")
include("${SURGE_DIR}/src/cmake/lib.cmake")
add_compile_options(-w -fno-math-errno -fno-trapping-math -msse4.1 -mfpmath=sse -mno-mmx
	$<$<COMPILE_LANGUAGE:CXX>:-fno-char8_t>)
add_library(simde INTERFACE)
target_include_directories(simde INTERFACE "${SURGE_DIR}/libs/simde")
add_library(surge::simde ALIAS simde)
add_library(surge-juce INTERFACE)

include("${SURGE_DIR}/src/cmake/CmakeRC.cmake")
add_subdirectory("${SURGE_DIR}/libs/sst/sst-cmake" sst-cmake EXCLUDE_FROM_ALL)
add_subdirectory("${SURGE_DIR}/src/lua" surge-lua-src EXCLUDE_FROM_ALL)
add_subdirectory("${SURGE_DIR}/src/platform" surge-platform EXCLUDE_FROM_ALL)
add_subdirectory("${SURGE_DIR}/src/common" surge-common EXCLUDE_FROM_ALL)

# Upstream names one library by the top folder, which is another one here.
foreach(_property SOURCES INCLUDE_DIRECTORIES)
	get_target_property(_list surge-common ${_property})
	string(REPLACE "${CMAKE_SOURCE_DIR}/libs/" "${SURGE_DIR}/libs/" _list "${_list}")
	set_target_properties(surge-common PROPERTIES ${_property} "${_list}")
endforeach()

# Folders are found the way of Kanso.
get_target_property(_list sst-plugininfra SOURCES)
list(FILTER _list EXCLUDE REGEX "paths_linux.cpp$")
list(APPEND _list "${CMAKE_CURRENT_LIST_DIR}/../src/Paths.cpp")
set_target_properties(sst-plugininfra PROPERTIES SOURCES "${_list}")
