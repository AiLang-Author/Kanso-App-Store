kanso_port_program(Tolmach
    PACKAGE_DATA Dictionaries
    PACKAGE_SECTION productivity
    PACKAGE_CATEGORY Productivity-Office
)
# Deskbar package link: kits this port calls.
if(TARGET Tolmach)
	target_link_libraries(Tolmach PRIVATE kanso_translation_so)
endif()
