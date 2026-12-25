# Qt-only stand-in. AUTOUIC stays off because ki18n_wrap_ui runs qt6_wrap_ui.
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_INCLUDE_CURRENT_DIR_IN_INTERFACE ON)

include(ECMAddAppIcon)

# KMyMoney's Linux path includes Qt DBus directly. It is a stock Qt module.
find_package(Qt6 QUIET COMPONENTS DBus)
if(TARGET Qt6::DBus)
  link_libraries(Qt6::DBus)
endif()
