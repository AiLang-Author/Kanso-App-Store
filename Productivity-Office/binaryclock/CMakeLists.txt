# The screensaver is a separate add-on. The application Makefile
# lists the four sources in Application/.
kanso_port_program(BinaryClock
    PACKAGE_SECTION productivity
    PACKAGE_CATEGORY Productivity-Office
)
# Deskbar package link: kits this port calls.
if(TARGET BinaryClock)
	target_link_libraries(BinaryClock PRIVATE kanso_translation_so)
endif()
