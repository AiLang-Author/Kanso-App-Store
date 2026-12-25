kanso_port_program(MoeAI
	PACKAGE_VERSION 2.0.0
	PACKAGE_SECTION applets
	PACKAGE_CATEGORY Desktop-Input
	OUTPUT_NAME "Moe-AI"
	PACKAGE_NAME moe
	PACKAGE_NET no
	PACKAGE_DATA mascots
	PACKAGE_SUMMARY "Desktop mascot that sits on the active window"
	DEFINES __HAIKU__
	LIBS z
	EXCLUDE
		source/haiku/.*
		source/MoeTimer.cpp
)
target_include_directories(kanso_port_MoeAI PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/source)
if(TARGET MoeAI)
	target_include_directories(MoeAI PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/source)
	target_link_libraries(MoeAI PRIVATE kanso_tracker_so kanso_translation_so)
endif()
