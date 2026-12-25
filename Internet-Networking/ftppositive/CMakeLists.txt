kanso_port_program(FtpPositive
	PACKAGE_SECTION internet
	PACKAGE_CATEGORY Internet-Networking
	PACKAGE_NET yes
	EXCLUDE add-ons/encoders/euc_encoder.cpp add-ons/encoders/sjis_encoder.cpp
)
# Deskbar package link: kits this port calls.
if(TARGET FtpPositive)
	target_link_libraries(FtpPositive PRIVATE kanso_tracker_so kanso_translation_so)
endif()
