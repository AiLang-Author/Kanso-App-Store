kanso_port_program(MedicationManager
    PACKAGE_SECTION productivity
    PACKAGE_CATEGORY Productivity-Office
    PACKAGE_MENU "Medication Manager"
    PACKAGE_SUMMARY "Medications, doses, insulin and glucose readings"
    OUTPUT_NAME MedicationManager
    PACKAGE_VERSION 1.2.0
    LIBS sqlite3
)
# The CSV export's save panel is BFilePanel, in libtracker.
if(TARGET MedicationManager)
	target_link_libraries(MedicationManager PRIVATE kanso_tracker_so)
endif()
