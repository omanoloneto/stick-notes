cmake_minimum_required(VERSION 3.21)
project(StickyNotes VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(MSVC)
    add_compile_options(/utf-8)
endif()

include(CTest)
include(GNUInstallDirs)
find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Network)

add_library(notes STATIC
    desktop/src/NoteStore.cpp
    desktop/src/NoteWindow.cpp
    desktop/src/Notebook.cpp
)
target_include_directories(notes PUBLIC desktop/src)
target_link_libraries(notes PUBLIC Qt6::Widgets Qt6::Network)
target_compile_definitions(notes PUBLIC STICKY_VERSION="${PROJECT_VERSION}")

add_executable(sticky-notes WIN32 MACOSX_BUNDLE desktop/src/main.cpp desktop/assets/icons.qrc)
target_link_libraries(sticky-notes PRIVATE notes)
if(APPLE)
    set(ICON desktop/assets/sticky-notes.icns)
    set_source_files_properties(${ICON} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_sources(sticky-notes PRIVATE ${ICON})
    set_target_properties(sticky-notes PROPERTIES
        OUTPUT_NAME "Sticky Notes Qt"
        MACOSX_BUNDLE_BUNDLE_NAME "Sticky Notes Qt"
        MACOSX_BUNDLE_GUI_IDENTIFIER co.akari.StickyNotesQt
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_ICON_FILE sticky-notes.icns)
elseif(WIN32)
    target_sources(sticky-notes PRIVATE desktop/assets/windows.rc)
    target_include_directories(sticky-notes PRIVATE desktop/assets)
endif()

install(TARGETS sticky-notes BUNDLE DESTINATION . RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    install(FILES desktop/assets/co.akari.StickyNotes.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES desktop/assets/sticky-notes.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps RENAME co.akari.StickyNotes.png)
    install(FILES desktop/assets/sticky-notes.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps RENAME co.akari.StickyNotes.svg)
    install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/sticky-notes RENAME copyright)

    set(CPACK_GENERATOR DEB)
    set(CPACK_PACKAGE_NAME sticky-notes)
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Desktop sticky notes with themes, rich text and offline autosave")
    set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/omanoloneto/stick-notes")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Manolo Neto <6072918+omanoloneto@users.noreply.github.com>")
    set(CPACK_DEBIAN_PACKAGE_SECTION utils)
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-qpa-plugins")
    set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-wayland")
    set(CPACK_STRIP_FILES ON)
    include(CPack)
endif()

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(notes-tests desktop/tests/NotesTests.cpp)
    target_link_libraries(notes-tests PRIVATE notes Qt6::Test)
    add_test(NAME notes-tests COMMAND notes-tests)
    set_tests_properties(notes-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
