kanso_port_program(Vision
	PACKAGE_SECTION internet
	PACKAGE_CATEGORY Internet-Networking
	PACKAGE_NET yes
	OUTPUT_NAME Vision
	PACKAGE_SUMMARY "IRC client"
	EXCLUDE LuaScript.cpp TestScript.cpp
	DEFINES "VERSION_STRING=\"0.10.6\""
	LIBS kanso_tracker_so kanso_translation_so kanso_bnetapi
)
