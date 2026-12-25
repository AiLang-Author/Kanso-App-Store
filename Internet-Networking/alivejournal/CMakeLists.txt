kanso_port_program(AliveJournal
	PACKAGE_SECTION internet
	PACKAGE_CATEGORY Internet-Networking
	PACKAGE_NET yes
	OUTPUT_NAME AliveJournal
)

set(_alivejournal_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/src
	${CMAKE_CURRENT_SOURCE_DIR}/src/BubbleHelper
	${CMAKE_CURRENT_SOURCE_DIR}/src/CommandBlockManager
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJAboutWindow
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJAboutWindow/LJAboutMainView
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJAboutWindow/LJAboutMainView/LJIconView
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJAccount
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJAccount/LJViewFriends
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJAccount/LJViewFriendsOf
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJAccount/LJViewHistory
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJEventEditor
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJLoginWindow
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJLoginWindow/LJLogoView
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJPostOptionsWindow
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJPostOptionsWindow/LJPostOptionsWindowMainView
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJSettings
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJSettings/LJSettingsViewNetwork
	${CMAKE_CURRENT_SOURCE_DIR}/src/LJApplication/LJWriter
	${CMAKE_CURRENT_SOURCE_DIR}/src/ListItems
	${CMAKE_CURRENT_SOURCE_DIR}/src/ResponseBlockManager
	${CMAKE_CURRENT_SOURCE_DIR}/src/SettingsFile
)
target_include_directories(kanso_port_AliveJournal PRIVATE ${_alivejournal_dirs})
if(TARGET AliveJournal)
	target_include_directories(AliveJournal PRIVATE ${_alivejournal_dirs})
endif()
# Deskbar package link: kits this port calls.
if(TARGET AliveJournal)
	target_link_libraries(AliveJournal PRIVATE kanso_translation_so kanso_bnetapi)
endif()
