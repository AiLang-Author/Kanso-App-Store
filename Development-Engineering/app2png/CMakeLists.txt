kanso_port_program(App2Png
    PACKAGE_SECTION none
    PACKAGE_CATEGORY Development-Engineering
    OUTPUT_NAME app2png
)
if(TARGET App2Png)
	target_link_libraries(App2Png PRIVATE kanso_translation_so)
endif()
