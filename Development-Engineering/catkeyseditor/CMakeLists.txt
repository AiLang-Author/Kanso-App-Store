# The editor. The Pootle client (PootleGUI, shared/PootleAPI) is a second
# program and is not built.
kanso_port_program(CatKeysEditor
    PACKAGE_SECTION development
    PACKAGE_CATEGORY Development-Engineering
    LIBS kanso_tracker_so
    PACKAGE_MENU "CatKeys Editor"
    EXCLUDE "PootleGUI/.*" "PootleAPI/.*" PootleInterop.cpp
)
set(_dirs ${CMAKE_CURRENT_SOURCE_DIR}/shared)
target_include_directories(kanso_port_CatKeysEditor PRIVATE ${_dirs})
if(TARGET CatKeysEditor)
	target_include_directories(CatKeysEditor PRIVATE ${_dirs})
endif()
