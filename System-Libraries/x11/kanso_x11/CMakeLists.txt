# In-process Xlib. Each X toplevel is a BWindow, so app_server draws the
# chrome. Plugin editors (LV2, CLAP, VST3, VST2) are the same kind of window.
add_library(kanso_x11 STATIC
	src/Shim.cpp
	src/Plugin.cpp
)
target_include_directories(kanso_x11
	PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
	PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
	PRIVATE ${KANSO_SOURCE_DIR}/libs/include/flat
)
kanso_configure_kit(kanso_x11)

# Open twice, close from a second thread while the first still has a
# window, and require both closes to return.
add_executable(kanso_x11_close_display tests/close_display.cpp)
target_include_directories(kanso_x11_close_display
	PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include
	PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
	PRIVATE ${KANSO_SOURCE_DIR}/libs/include/flat
)
target_link_libraries(kanso_x11_close_display PRIVATE kanso_x11)
target_compile_definitions(kanso_x11_close_display PRIVATE _GNU_SOURCE)
