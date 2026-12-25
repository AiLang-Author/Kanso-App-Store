kanso_port_program(ImageToIcon
	PACKAGE_SECTION media
	PACKAGE_CATEGORY Graphics-Design
	OUTPUT_NAME ImageToIcon
)
# Deskbar package link: kits this port calls.
if(TARGET ImageToIcon)
	target_link_libraries(ImageToIcon PRIVATE kanso_translation_so)
endif()
