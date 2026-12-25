kanso_port_program(BeShare
	PACKAGE_SECTION internet
	PACKAGE_CATEGORY Internet-Networking
	PACKAGE_NET yes
	OUTPUT_NAME BeShare
	DEFINES
		_BSD_SOURCE
		MUSCLE_ENABLE_ZLIB_ENCODING
		MUSCLE_AVOID_IPV6
		MUSCLE_NO_EXCEPTIONS
		MUSCLE_USE_PTHREADS
		MUSCLE_64_BIT_PLATFORM
		MUSCLE_USE_BE_API
)

# The app's own headers come first: some share a name with a Kanso header.
set(_beshare_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/muscle
)
target_include_directories(kanso_port_BeShare BEFORE PRIVATE ${_beshare_dirs})
if(TARGET BeShare)
	target_include_directories(BeShare BEFORE PRIVATE ${_beshare_dirs})
endif()
if(TARGET BeShare)
	target_link_libraries(BeShare PRIVATE kanso_tracker_so kanso_translation_so z)
endif()
