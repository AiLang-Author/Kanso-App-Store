if(NOT TARGET Qt6::Core)
  find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Xml)
endif()
if(NOT TARGET Qt6::Network)
  find_package(Qt6 REQUIRED COMPONENTS Network)
endif()

get_filename_component(KF6QT_PREFIX "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)

if(NOT TARGET kf6qt)
  add_library(kf6qt SHARED IMPORTED)
  set_target_properties(kf6qt PROPERTIES
    IMPORTED_LOCATION "${KF6QT_PREFIX}/lib/libkf6qt.so"
    INTERFACE_INCLUDE_DIRECTORIES "${KF6QT_PREFIX}/include"
    INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${KF6QT_PREFIX}/include"
    INTERFACE_LINK_LIBRARIES "Qt6::Core;Qt6::Gui;Qt6::Widgets;Qt6::Xml;Qt6::Network;gmp")
endif()

function(kf6qt_interface name)
  if(TARGET ${name})
    return()
  endif()
  add_library(${name} INTERFACE IMPORTED)
  set_target_properties(${name} PROPERTIES
    INTERFACE_LINK_LIBRARIES "kf6qt"
    INTERFACE_INCLUDE_DIRECTORIES "${KF6QT_PREFIX}/include"
    INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${KF6QT_PREFIX}/include")
endfunction()
