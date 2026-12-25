kanso_port_program(BSAP
	PACKAGE_SECTION productivity
	PACKAGE_CATEGORY Productivity-Office
	OUTPUT_NAME BSAP
	EXCLUDE bydpdict.cpp engine_sq2.cpp main.cpp
)
# Deskbar package link: kits this port calls.
if(TARGET BSAP)
	target_link_libraries(BSAP PRIVATE kanso_tracker_so)
endif()
