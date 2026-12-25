cmake_minimum_required(VERSION 3.16)
project(kf6qt VERSION 6.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Xml Network)

set(KF6QT_FLAGS
  -O2 -fPIC -march=x86-64 -mtune=generic -msse2
  -mno-sse3 -mno-ssse3 -mno-sse4.1 -mno-sse4.2
  -mno-avx -mno-avx2 -mno-avx512f -mno-aes -mno-pclmul
  -mno-f16c -mno-fma -mno-bmi -mno-bmi2 -mno-xop -mno-sha
  -mno-3dnow -mno-3dnowa)

add_library(kf6qt SHARED
  src/kf6qt.cpp
  src/alkvalue.cpp
  include/kf6qt.h
  include/qt6keychain/keychain.h)
target_compile_options(kf6qt PRIVATE ${KF6QT_FLAGS})
target_include_directories(kf6qt PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(kf6qt
  PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Xml Qt6::Network gmp
  PRIVATE z)
set_target_properties(kf6qt PROPERTIES
  VERSION ${PROJECT_VERSION}
  SOVERSION 6
  OUTPUT_NAME kf6qt)

install(TARGETS kf6qt LIBRARY DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)
install(PROGRAMS src/kcfggen.py DESTINATION libexec/kf6qt)

install(FILES
  cmake/ECMConfig.cmake
  cmake/ECMConfigVersion.cmake
  cmake/KDEInstallDirs.cmake
  cmake/KDECMakeSettings.cmake
  cmake/KDECompilerSettings.cmake
  cmake/KDEGitCommitHooks.cmake
  cmake/ECMInstallIcons.cmake
  cmake/ECMAddAppIcon.cmake
  DESTINATION lib/cmake/ECM)

install(FILES
  cmake/KF6Config.cmake
  cmake/KF6ConfigVersion.cmake
  DESTINATION lib/cmake/KF6)
install(FILES cmake/kf6qt-import.cmake
  DESTINATION lib/cmake/kf6qt)
install(FILES
  cmake/LibAlkimia6Config.cmake
  cmake/LibAlkimia6ConfigVersion.cmake
  DESTINATION lib/cmake/LibAlkimia6)
install(FILES
  cmake/Qt6KeychainConfig.cmake
  cmake/Qt6KeychainConfigVersion.cmake
  DESTINATION lib/cmake/Qt6Keychain)
