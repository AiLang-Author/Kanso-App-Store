kanso_port_program(TAResizer
    PACKAGE_SECTION media
    PACKAGE_CATEGORY Graphics-Design
)
# Deskbar package link: kits this port calls.
if(TARGET TAResizer)
	target_link_libraries(TAResizer PRIVATE kanso_tracker_so kanso_translation_so)
endif()
