set(KF6_VERSION 6.1.0)
set(KF6_FOUND TRUE)

include("${CMAKE_CURRENT_LIST_DIR}/../kf6qt/kf6qt-import.cmake")

set(_KF6QT_COMPONENTS
  Archive
  CoreAddons
  Config
  ConfigWidgets
  Crash
  I18n
  Completion
  KCMUtils
  ItemModels
  ItemViews
  Service
  XmlGui
  TextWidgets
  Notifications
  KIO
  Codecs
  WidgetsAddons
  ConfigCore
  ConfigGui
  KIOCore
  KIOGui
  KIOWidgets
  KIOFileWidgets)

foreach(_comp ${_KF6QT_COMPONENTS})
  kf6qt_interface(KF6::${_comp})
endforeach()

# Found for the components KMyMoney requires. Holidays, Contacts, Activities
# and DocTools stay unset so those features remain off.
set(_KF6QT_FOUND_COMPONENTS
  Archive CoreAddons Config ConfigWidgets Crash I18n Completion KCMUtils
  ItemModels ItemViews Service XmlGui TextWidgets Notifications KIO)
foreach(_comp ${_KF6QT_FOUND_COMPONENTS})
  set(KF6_${_comp}_FOUND TRUE)
endforeach()

set(KF6QT_KCFGGEN "${KF6QT_PREFIX}/libexec/kf6qt/kcfggen.py")

function(kconfig_add_kcfg_files _first)
  set(_outs)
  foreach(_file ${ARGN})
    get_filename_component(_abs "${_file}" ABSOLUTE)
    get_filename_component(_base "${_abs}" NAME_WE)
    set(_cpp "${CMAKE_CURRENT_BINARY_DIR}/${_base}.cpp")
    set(_hdr "${CMAKE_CURRENT_BINARY_DIR}/${_base}.h")
    set(_deps "${_abs}" "${KF6QT_KCFGGEN}")
    file(STRINGS "${_abs}" _fileline REGEX "^File=")
    if(_fileline)
      string(REGEX REPLACE "^File=" "" _kcfg "${_fileline}")
      string(STRIP "${_kcfg}" _kcfg)
      string(REPLACE "\"" "" _kcfg "${_kcfg}")
      if(NOT IS_ABSOLUTE "${_kcfg}")
        get_filename_component(_kcfg "${_kcfg}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
      endif()
      list(APPEND _deps "${_kcfg}")
    endif()
    add_custom_command(
      OUTPUT "${_hdr}" "${_cpp}"
      COMMAND python3 "${KF6QT_KCFGGEN}" --kcfgc "${_abs}" --out "${CMAKE_CURRENT_BINARY_DIR}"
      DEPENDS ${_deps}
      WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
      VERBATIM)
    list(APPEND _outs "${_cpp}")
  endforeach()
  if(TARGET ${_first})
    get_target_property(_srcs ${_first} SOURCES)
    set(_add)
    foreach(_src ${_outs})
      if(NOT _src IN_LIST _srcs)
        list(APPEND _add "${_src}")
      endif()
    endforeach()
    if(_add)
      target_sources(${_first} PRIVATE ${_add})
    endif()
  else()
    set(${_first} ${${_first}} ${_outs} PARENT_SCOPE)
  endif()
endfunction()

function(ki18n_wrap_ui _var)
  if(NOT ARGN)
    return()
  endif()
  # KDE's macro passes uic --include so a .ui consumer sees i18n() without a
  # direct KLocalizedString include. securitiesdlg.cpp relies on that.
  if(NOT TARGET Qt6::uic)
    message(FATAL_ERROR "ki18n_wrap_ui: Qt6::uic was not found")
  endif()
  set(_outs)
  foreach(_ui ${ARGN})
    get_filename_component(_abs "${_ui}" ABSOLUTE)
    get_filename_component(_base "${_ui}" NAME_WE)
    set(_out "${CMAKE_CURRENT_BINARY_DIR}/ui_${_base}.h")
    add_custom_command(
      OUTPUT "${_out}"
      COMMAND "$<TARGET_FILE:Qt6::uic>" --include KLocalizedString -o "${_out}" "${_abs}"
      MAIN_DEPENDENCY "${_abs}"
      DEPENDS "${_abs}"
      COMMENT "Generating ui_${_base}.h"
      VERBATIM)
    list(APPEND _outs "${_out}")
  endforeach()
  set(${_var} ${${_var}} ${_outs} PARENT_SCOPE)
endfunction()

function(ki18n_install)
endfunction()

function(kcoreaddons_add_plugin _name)
  cmake_parse_arguments(PARSE_ARGV 1 ARG "STATIC" "INSTALL_NAMESPACE" "SOURCES")
  if(ARG_STATIC)
    add_library(${_name} STATIC ${ARG_SOURCES})
  else()
    add_library(${_name} MODULE ${ARG_SOURCES})
    set_target_properties(${_name} PROPERTIES
      PREFIX ""
      LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/plugins/${ARG_INSTALL_NAMESPACE}")
    install(TARGETS ${_name}
      LIBRARY DESTINATION "${KDE_INSTALL_PLUGINDIR}/${ARG_INSTALL_NAMESPACE}")
  endif()
  target_include_directories(${_name} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}")
endfunction()

function(kcoreaddons_target_static_plugins)
endfunction()
