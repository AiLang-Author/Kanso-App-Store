kanso_port_program(CoveredCalc
	PACKAGE_SECTION productivity
	PACKAGE_CATEGORY Productivity-Office
	OUTPUT_NAME CoveredCalc
	PACKAGE_DATA Covers Keymaps Languages
	DEFINES
		BEOS
)

# For #include "..." the app's own headers come first: some share a name
# with a Kanso header. #include <...> still finds Kanso's.
set(_coveredcalc_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/CoveredCalcBe
	${CMAKE_CURRENT_SOURCE_DIR}/Engine
	${CMAKE_CURRENT_SOURCE_DIR}/Skin
	${CMAKE_CURRENT_SOURCE_DIR}/UI
	${CMAKE_CURRENT_SOURCE_DIR}/Storage
	${CMAKE_CURRENT_SOURCE_DIR}/Application
	${CMAKE_CURRENT_SOURCE_DIR}/XML
	${CMAKE_CURRENT_SOURCE_DIR}/General
	${CMAKE_CURRENT_SOURCE_DIR}/Bitmap
	${CMAKE_CURRENT_SOURCE_DIR}/Utility
	${CMAKE_CURRENT_SOURCE_DIR}/libexpatBe
	${CMAKE_CURRENT_SOURCE_DIR}/ColumnListViewBe
	${CMAKE_CURRENT_SOURCE_DIR}/UI/Dialog
	${CMAKE_CURRENT_SOURCE_DIR}/UI/UIComponent
	${CMAKE_CURRENT_SOURCE_DIR}/UI/DialogUtility
	${CMAKE_CURRENT_SOURCE_DIR}/UI/Message
	${CMAKE_CURRENT_SOURCE_DIR}/UI/Control
	${CMAKE_CURRENT_SOURCE_DIR}/XML/NanchatteDOM
)
list(TRANSFORM _coveredcalc_dirs PREPEND "SHELL:-iquote ")
target_compile_options(kanso_port_CoveredCalc PRIVATE ${_coveredcalc_dirs})
if(TARGET CoveredCalc)
	target_compile_options(CoveredCalc PRIVATE ${_coveredcalc_dirs})
endif()
if(TARGET CoveredCalc)
	target_link_libraries(CoveredCalc PRIVATE kanso_tracker_so kanso_translation_so expat)
endif()
