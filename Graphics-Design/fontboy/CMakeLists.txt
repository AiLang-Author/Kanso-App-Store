# TestFFont.cpp and the SplitPane demo are separate programs.
kanso_port_program(FontBoy
    PACKAGE_SECTION media
    PACKAGE_CATEGORY Graphics-Design
    LIBS kanso_translation_so kanso_textencoding
    EXCLUDE TestFFont.cpp "Demo/.*"
)
set(_dirs ${CMAKE_CURRENT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR}/src/alien/FFont ${CMAKE_CURRENT_SOURCE_DIR}/src/alien/SplitPane ${CMAKE_CURRENT_SOURCE_DIR}/src/alien/TPreferences ${CMAKE_CURRENT_SOURCE_DIR}/src/toolclasses/Colors ${CMAKE_CURRENT_SOURCE_DIR}/src/toolclasses/MultiBoxView ${CMAKE_CURRENT_SOURCE_DIR}/src/toolclasses/StatusSlider )
target_include_directories(kanso_port_FontBoy PRIVATE ${_dirs})
if(TARGET FontBoy)
	target_include_directories(FontBoy PRIVATE ${_dirs})
endif()
