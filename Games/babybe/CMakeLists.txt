kanso_port_program(BabyBe
	PACKAGE_SECTION system
	PACKAGE_CATEGORY Games
	OUTPUT_NAME BabyBe
)
# Deskbar package link: kits this port calls.
if(TARGET BabyBe)
	target_link_libraries(BabyBe PRIVATE $<TARGET_FILE:kanso_media> kanso_media_plugin)
	add_dependencies(BabyBe kanso_media)
	find_library(KANSO_ASOUND asound)
	if(KANSO_ASOUND)
		target_link_libraries(BabyBe PRIVATE ${KANSO_ASOUND})
	endif()
endif()
