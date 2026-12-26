# Qt-only stand-in. AUTOUIC stays off because ki18n_wrap_ui runs qt6_wrap_ui.
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_INCLUDE_CURRENT_DIR_IN_INTERFACE ON)

# pluginInterfaces() keeps the host pointers in a function-local static.
# With the default static libraries, each plugin links its own copy, so
# viewInterface() is null inside the plugin and Q_CHECK_PTR aborts.
# One shared kmm_plugin is the copy every plugin and the executable link.
set(BUILD_SHARED_LIBS ON)

include(ECMAddAppIcon)

# KMyMoney's Linux path includes Qt DBus directly. It is a stock Qt module.
find_package(Qt6 QUIET COMPONENTS DBus)
if(TARGET Qt6::DBus)
  link_libraries(Qt6::DBus)
endif()
