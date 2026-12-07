cmake_minimum_required(VERSION 3.10)
project(labwc-tweaks
    VERSION 0.2.0
    LANGUAGES CXX
)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

include(Config.cmake)

# QtCreator doesn't use the system locale and I see no way to prefix with LANG=XYZ.UTF-8 the command,
# so enabling these 2 settings we can test any language, see initLocale() in main.cpp.
set(PROJECT_TRANSLATION_TEST_ENABLED 0 CACHE STRING "Whether to enable translation testing [default: 0]")
set(PROJECT_TRANSLATION_TEST_LANGUAGE "en" CACHE STRING "Country code of language to test in IDE [default: en]")
set(PROJECT_QT_VERSION 6 CACHE STRING "Qt version to use [Default: 6]")
option(PROJECT_TRANSLATIONS_UPDATE "Update source translations [default: OFF]" OFF)

if(ASAN)
  MESSAGE(NOTICE "Use Address Sanitizer")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address -fsanitize=undefined")
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fsanitize=address -fsanitize=undefined")
endif()

find_package(QT NAMES Qt${PROJECT_QT_VERSION})
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets LinguistTools)
find_package(PkgConfig REQUIRED)
pkg_search_module(GLIB REQUIRED glib-2.0)
find_package(LibXml2 REQUIRED)

set(PROJECT_SOURCES
    src/main.cpp
    src/maindialog.cpp src/maindialog.h

    src/layoutmodel.cpp src/layoutmodel.h

    src/environment.cpp src/environment.h
    src/setting.cpp src/setting.h
    src/settings.cpp src/settings.h
    src/xml.cpp src/xml.h
    src/xml-utils.cpp src/xml-utils.h
    src/xml-prettify.cpp src/xml-prettify.h
    src/find-themes.cpp src/find-themes.h
    src/pair.h
    src/parse-bool.cpp src/parse-bool.h
    src/nodename.cpp src/nodename.h

    src/appearance.cpp src/appearance.h src/appearance.ui
    src/theme-config.cpp src/theme-config.h
    src/behaviour.cpp src/behaviour.h src/behaviour.ui
    src/mouse.cpp src/mouse.h src/mouse.ui
    src/libinput-devices.cpp src/libinput-devices.h
    src/accel-curve.cpp src/accel-curve.h
    src/accel-curve-editor.cpp src/accel-curve-editor.h
    src/keyboard.cpp src/keyboard.h src/keyboard.ui
    src/shortcuts.cpp src/shortcuts.h src/shortcuts.ui
    src/desktops.cpp src/desktops.h src/desktops.ui
    src/desktops-config.cpp src/desktops-config.h
    src/windowswitcher.cpp src/windowswitcher.h src/windowswitcher.ui
    src/windowswitcher-config.cpp src/windowswitcher-config.h
    src/regions.cpp src/regions.h src/regions.ui
    src/regions-config.cpp src/regions-config.h
    src/windowrules.cpp src/windowrules.h src/windowrules.ui
    src/windowrule.cpp src/windowrule.h
    src/windowrule-dialog.cpp src/windowrule-dialog.h
    src/mousebinds.cpp src/mousebinds.h src/mousebinds.ui
    src/mousebind.cpp src/mousebind.h
    src/mousebind-dialog.cpp src/mousebind-dialog.h
    src/keybind.cpp src/keybind.h
    src/keybindmodel.cpp src/keybindmodel.h
    src/keybind-recorder.cpp src/keybind-recorder.h
    src/keybind-dialog.cpp src/keybind-dialog.h
    src/touchscreen.cpp src/touchscreen.h src/touchscreen.ui
    src/tablet.cpp src/tablet.h src/tablet.ui
    src/tablet-config.cpp src/tablet-config.h
    src/about.cpp src/about.h src/about.ui
    src/template.cpp src/template.h src/template.ui
)
set(PROJECT_OTHER_FILES
    .github/workflows/build.yml
    README.md
)
file(GLOB PROJECT_TRANSLATION_SOURCES "${PROJECT_TRANSLATIONS_DIR}/*")
source_group("" FILES
    ${PROJECT_SOURCES}
    ${PROJECT_TRANSLATION_SOURCES}
)
#===================================================================================================
# Translations
#===================================================================================================
include(GNUInstallDirs)
include(LXQtTranslate)

lxqt_translate_ts(PROJECT_QM_FILES
    SOURCES             ${PROJECT_SOURCES}
    TEMPLATE            ${PROJECT_ID}
    TRANSLATION_DIR     "${PROJECT_TRANSLATIONS_DIR}"
    UPDATE_TRANSLATIONS ${PROJECT_TRANSLATIONS_UPDATE}
    INSTALL_DIR         "${CMAKE_INSTALL_DATADIR}/${PROJECT_ID}/translations"
)
lxqt_translate_desktop(PROJECT_DESKTOP_FILES
    SOURCES         "${CMAKE_BINARY_DIR}/${PROJECT_APPSTREAM_ID}.desktop.in"
    TRANSLATION_DIR "${PROJECT_TRANSLATIONS_DIR}"
    USE_YAML
)

#===================================================================================================
# Tests
#===================================================================================================
include(CTest)

add_executable(t1000 tests/t1000-add-xpath-node.cpp tests/tap.cpp src/xml.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1000 PRIVATE ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1000 PRIVATE ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
add_test(t1000 t1000)

add_executable(t1001 tests/t1001-nodenames.cpp tests/tap.cpp src/parse-bool.cpp src/nodename.cpp src/xml-prettify.cpp)
target_link_libraries(t1001 PRIVATE ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1001 PRIVATE ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
add_test(t1001 t1001)

add_executable(t1002 tests/t1002-custom-profile.cpp tests/tap.cpp
    src/accel-curve.cpp src/accel-curve-editor.cpp src/accel-curve-editor.h
    src/mouse.cpp src/mouse.h src/mouse.ui src/libinput-devices.cpp src/find-themes.cpp
    src/settings.cpp src/setting.cpp src/environment.cpp
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1002 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1002 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
set_target_properties(t1002 PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_SOURCE_DIR}/src")
add_test(NAME t1002 COMMAND t1002)
set_tests_properties(t1002 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(t1003 tests/t1003-accel-curve.cpp tests/tap.cpp src/accel-curve.cpp)
target_link_libraries(t1003 PRIVATE ${GLIB_LDFLAGS})
target_include_directories(t1003 PRIVATE src ${GLIB_INCLUDE_DIRS})
add_test(NAME t1003 COMMAND t1003)

add_executable(t1004 tests/t1004-curve-settings.cpp tests/tap.cpp
    src/accel-curve.cpp src/accel-curve-editor.cpp src/accel-curve-editor.h
    src/libinput-devices.cpp src/settings.cpp src/setting.cpp src/environment.cpp
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1004 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1004 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
add_test(NAME t1004 COMMAND t1004)
set_tests_properties(t1004 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

#
# t1005 has been commented out as it relies on all project sources which does not play nicely with
# APPLICATION_VERSION, etc.
#
# set(APPLY_TEST_SOURCES ${PROJECT_SOURCES})
# list(REMOVE_ITEM APPLY_TEST_SOURCES src/main.cpp)
# add_executable(t1005 tests/t1005-curve-apply.cpp tests/tap.cpp ${APPLY_TEST_SOURCES})
# target_link_libraries(t1005 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
# target_include_directories(t1005 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
# set_target_properties(t1005 PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_SOURCE_DIR}/src")
# add_test(NAME t1005 COMMAND t1005)
# set_tests_properties(t1005 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(t1006 tests/t1006-remove-setting.cpp tests/tap.cpp
    src/xml.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1006 PRIVATE ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1006 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
add_test(NAME t1006 COMMAND t1006)

add_executable(t1007 tests/t1007-keybinds.cpp tests/tap.cpp
    src/keybind.cpp src/keybindmodel.cpp src/keybindmodel.h
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1007 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1007 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
add_test(NAME t1007 COMMAND t1007)
set_tests_properties(t1007 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(t1008 tests/t1008-appearance-theme.cpp tests/tap.cpp
    src/appearance.cpp src/appearance.h src/appearance.ui
    src/theme-config.cpp src/find-themes.cpp
    src/settings.cpp src/setting.cpp src/environment.cpp
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1008 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1008 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
set_target_properties(t1008 PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_SOURCE_DIR}/src")
add_test(NAME t1008 COMMAND t1008)
set_tests_properties(t1008 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(t1009 tests/t1009-core-snapping-menu.cpp tests/tap.cpp
    src/behaviour.cpp src/behaviour.h src/behaviour.ui
    src/keyboard.cpp src/keyboard.h src/keyboard.ui src/layoutmodel.cpp
    src/find-themes.cpp src/settings.cpp src/setting.cpp src/environment.cpp
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1009 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1009 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
set_target_properties(t1009 PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_SOURCE_DIR}/src")
add_test(NAME t1009 COMMAND t1009)
set_tests_properties(t1009 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(t1010 tests/t1010-desktops.cpp tests/tap.cpp
    src/desktops.cpp src/desktops.h src/desktops.ui src/desktops-config.cpp
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1010 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1010 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
set_target_properties(t1010 PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_SOURCE_DIR}/src")
add_test(NAME t1010 COMMAND t1010)
set_tests_properties(t1010 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(t1011 tests/t1011-windowswitcher.cpp tests/tap.cpp
    src/windowswitcher.cpp src/windowswitcher.h src/windowswitcher.ui src/windowswitcher-config.cpp
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1011 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1011 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
set_target_properties(t1011 PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_SOURCE_DIR}/src")
add_test(NAME t1011 COMMAND t1011)
set_tests_properties(t1011 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(t1012 tests/t1012-regions-margins.cpp tests/tap.cpp
    src/regions.cpp src/regions.h src/regions.ui src/regions-config.cpp
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1012 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1012 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
set_target_properties(t1012 PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_SOURCE_DIR}/src")
add_test(NAME t1012 COMMAND t1012)
set_tests_properties(t1012 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(t1013 tests/t1013-windowrules.cpp tests/tap.cpp
    src/windowrules.cpp src/windowrules.h src/windowrules.ui
    src/windowrule.cpp src/windowrule-dialog.cpp src/keybind.cpp
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1013 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1013 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
set_target_properties(t1013 PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_SOURCE_DIR}/src")
add_test(NAME t1013 COMMAND t1013)
set_tests_properties(t1013 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(t1014 tests/t1014-mousebinds.cpp tests/tap.cpp
    src/mousebinds.cpp src/mousebinds.h src/mousebinds.ui
    src/mousebind.cpp src/mousebind-dialog.cpp src/keybind.cpp
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1014 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1014 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
set_target_properties(t1014 PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_SOURCE_DIR}/src")
add_test(NAME t1014 COMMAND t1014)
set_tests_properties(t1014 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(t1015 tests/t1015-touch-tablet.cpp tests/tap.cpp
    src/touchscreen.cpp src/touchscreen.h src/touchscreen.ui
    src/tablet.cpp src/tablet.h src/tablet.ui src/tablet-config.cpp
    src/libinput-devices.cpp src/settings.cpp src/setting.cpp src/environment.cpp
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1015 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1015 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
set_target_properties(t1015 PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_SOURCE_DIR}/src")
add_test(NAME t1015 COMMAND t1015)
set_tests_properties(t1015 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(t1016 tests/t1016-libinput-devices.cpp tests/tap.cpp
    src/accel-curve.cpp src/accel-curve-editor.cpp src/accel-curve-editor.h
    src/mouse.cpp src/mouse.h src/mouse.ui src/libinput-devices.cpp src/find-themes.cpp
    src/settings.cpp src/setting.cpp src/environment.cpp
    src/xml.cpp src/xml-utils.cpp src/xml-prettify.cpp src/parse-bool.cpp src/nodename.cpp)
target_link_libraries(t1016 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${GLIB_LDFLAGS} ${LIBXML2_LIBRARIES})
target_include_directories(t1016 PRIVATE src ${GLIB_INCLUDE_DIRS} ${LIBXML2_INCLUDE_DIR})
set_target_properties(t1016 PROPERTIES AUTOUIC_SEARCH_PATHS "${CMAKE_SOURCE_DIR}/src")
add_test(NAME t1016 COMMAND t1016)
set_tests_properties(t1016 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

#===================================================================================================
# Application
#===================================================================================================
qt_add_executable(${PROJECT_NAME} MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
    ${PROJECT_DESKTOP_FILES}
    ${PROJECT_OTHER_FILES}
    ${PROJECT_QM_FILES}
    ${PROJECT_TRANSLATION_SOURCES}
)
set(PROJECT_ICON_SYSTEM_PATH "${CMAKE_INSTALL_FULL_DATADIR}/icons/hicolor/scalable/apps")
file(COPY_FILE "${CMAKE_SOURCE_DIR}/data/${PROJECT_APPSTREAM_ID}.svg"
    "${CMAKE_BINARY_DIR}/${PROJECT_APPSTREAM_ID}.svg"
)
target_compile_definitions(${PROJECT_NAME} PRIVATE
    APPLICATION_NAME="${PROJECT_NAME}"
    APPLICATION_VERSION="${PROJECT_VERSION}"
    PROJECT_ID="${PROJECT_ID}"
    PROJECT_APPSTREAM_ID="${PROJECT_APPSTREAM_ID}"
    PROJECT_DATA_DIR="${CMAKE_INSTALL_FULL_DATADIR}/${PROJECT_NAME}"
    PROJECT_ICON_SYSTEM_PATH="${PROJECT_ICON_SYSTEM_PATH}"
    PROJECT_TRANSLATION_TEST_ENABLED=${PROJECT_TRANSLATION_TEST_ENABLED}
    PROJECT_TRANSLATION_TEST_LANGUAGE="${PROJECT_TRANSLATION_TEST_LANGUAGE}"
)
target_include_directories(${PROJECT_NAME} PRIVATE
    ${GLIB_INCLUDE_DIRS}
    ${LIBXML2_INCLUDE_DIR}
    src
)
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    ${GLIB_LDFLAGS}
    ${LIBXML2_LIBRARIES}
)
#target_link_options(${PROJECT_NAME} BEFORE PUBLIC -fsanitize=undefined PUBLIC -fsanitize=address)
#===================================================================================================
# Installation
#===================================================================================================
configure_file("${CMAKE_SOURCE_DIR}/data/${PROJECT_APPSTREAM_ID}.desktop.in"
    "${CMAKE_BINARY_DIR}/${PROJECT_APPSTREAM_ID}.desktop.in" @ONLY
)
configure_file("${CMAKE_SOURCE_DIR}/data/${PROJECT_APPSTREAM_ID}.appdata.xml.in"
    "${CMAKE_BINARY_DIR}/${PROJECT_APPSTREAM_ID}.appdata.xml" @ONLY
)
install(TARGETS ${PROJECT_NAME}
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES "${CMAKE_BINARY_DIR}/${PROJECT_APPSTREAM_ID}.appdata.xml"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/metainfo"
)
install(FILES "${PROJECT_DESKTOP_FILES}"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
)
install(FILES "${CMAKE_BINARY_DIR}/${PROJECT_APPSTREAM_ID}.svg"
    # Don't use PROJECT_ICON_SYSTEM_PATH here which is absolute and doesn't take prefixes into account
    DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
)
qt_finalize_executable(${PROJECT_NAME})
#===================================================================================================
# Configuration report
#===================================================================================================
message(STATUS "
Project name:                     ${PROJECT_NAME}
Version:                          ${PROJECT_VERSION}
Qt version:                       ${QT_VERSION}
Build type:                       ${CMAKE_BUILD_TYPE}
Install prefix:                   ${CMAKE_INSTALL_PREFIX}
Update translations before build: ${PROJECT_TRANSLATIONS_UPDATE}
")
