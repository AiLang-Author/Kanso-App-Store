# interface/AboutWindow.cpp is a vendored copy of the kit BAboutWindow.
# ResourceEdit.cpp includes the public AboutWindow.h.
kanso_port_program(ResourceEdit
    PACKAGE_SECTION development
    PACKAGE_CATEGORY Development-Engineering
)
# Deskbar package link: kits this port calls.
if(TARGET ResourceEdit)
	target_link_libraries(ResourceEdit PRIVATE kanso_tracker_so kanso_translation_so)
endif()
