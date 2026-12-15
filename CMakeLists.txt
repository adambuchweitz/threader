cmake_minimum_required(VERSION 3.21)
project(threader LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 Concurrent Test)

# Everything but main.cpp, shared by the app and the tests, so each source
# compiles once and a new file in src/ needs no line here.
file(GLOB threader_sources CONFIGURE_DEPENDS src/*.cpp src/*.h)
list(REMOVE_ITEM threader_sources ${CMAKE_SOURCE_DIR}/src/main.cpp)
add_library(threader_core STATIC ${threader_sources})
target_include_directories(threader_core PUBLIC src)
target_link_libraries(threader_core PUBLIC
  Qt6::Core Qt6::Gui Qt6::Network Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Concurrent)
if(MSVC)
  target_compile_options(threader_core PUBLIC /W4 /utf-8)
else()
  target_compile_options(threader_core PUBLIC -Wall -Wextra)
endif()
if(WIN32)
  target_link_libraries(threader_core PRIVATE shell32 ole32 uuid)
endif()

qt_add_executable(threader WIN32 MACOSX_BUNDLE src/main.cpp src/resources.qrc)
if(APPLE)
  set_target_properties(threader PROPERTIES OUTPUT_NAME Threader
    MACOSX_BUNDLE_GUI_IDENTIFIER com.adambuchweitz.threader)
endif()
target_link_libraries(threader PRIVATE threader_core)

# The tests load the real Main.qml, so they carry the resources too.
enable_testing()
add_executable(threader_tests tests/threader_tests.cpp src/resources.qrc)
target_link_libraries(threader_tests PRIVATE threader_core Qt6::Test)
add_test(NAME threader_tests COMMAND threader_tests)
set_tests_properties(threader_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

if(APPLE)
  install(TARGETS threader BUNDLE DESTINATION .)
  set(notices Threader.app/Contents/Resources/Licenses)
elseif(WIN32)
  install(TARGETS threader RUNTIME DESTINATION .)
  set(notices Licenses)
  if(MSVC)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
    include(InstallRequiredSystemLibraries)
  endif()
else()
  include(GNUInstallDirs)
  set(notices ${CMAKE_INSTALL_DATADIR}/doc/threader)
  install(TARGETS threader RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(FILES share/threader.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES share/threader.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
endif()

install(FILES LICENSE README.md
  licenses/LGPL-3.0-only.txt licenses/GPL-3.0-only.txt licenses/Qt-third-party.txt
  DESTINATION ${notices})
install(FILES src/fonts/LICENSE.txt DESTINATION ${notices} RENAME Geist.txt)
install(FILES src/icons/LICENSE DESTINATION ${notices} RENAME Lucide.txt)
