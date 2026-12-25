kanso_port_program(BatchRename
    PACKAGE_SECTION system
    PACKAGE_CATEGORY Files-Backup
    PACKAGE_MENU "Batch Rename"
    OUTPUT_NAME batchrename
)
set(_dirs ${CMAKE_CURRENT_SOURCE_DIR}/rename_actions)
target_include_directories(kanso_port_BatchRename PRIVATE ${_dirs})
if(TARGET BatchRename)
	target_include_directories(BatchRename PRIVATE ${_dirs})
endif()
