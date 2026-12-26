kanso_port_program(JoystickUtilizer
	NO_PACKAGE
	PACKAGE_SECTION preferences
	PACKAGE_CATEGORY Desktop-Input
	EXCLUDE input_device/InputDevice.cpp
)

# Installed path contains input_server/devices.
kanso_port_addon(JoystickUtilizerDevice
	KIND devices
	SOURCES
		input_device/InputDevice.cpp
		constants.cpp
		JoystickSettings.cpp
	INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}
)
