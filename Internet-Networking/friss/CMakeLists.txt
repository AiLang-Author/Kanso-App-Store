kanso_port_program(friss
	PACKAGE_SECTION internet
	PACKAGE_CATEGORY Internet-Networking
	PACKAGE_NET yes
	OUTPUT_NAME friss
	EXCLUDE ___parse_rdf.cpp
)
# Deskbar package link: kits this port calls.
if(TARGET friss)
	target_link_libraries(friss PRIVATE kanso_tracker_so kanso_translation_so kanso_bnetapi)
endif()
