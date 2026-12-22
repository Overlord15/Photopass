cmake_minimum_required(VERSION 3.16)
project(Photopass VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Works with Qt 6 (preferred) or Qt 5.15
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(Photopass
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/dropwidget.cpp
    src/dropwidget.h
    src/cropwidget.cpp
    src/cropwidget.h
    src/previewlabel.h
    src/layoutengine.cpp
    src/layoutengine.h
    src/papersizes.cpp
    src/papersizes.h
    resources/resources.qrc
)
target_link_libraries(Photopass PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

# ---- App logo: put Photopass.svg in the project root (same name as the app) ----
set(APP_ICON "${CMAKE_SOURCE_DIR}/Photopass.svg")
if(EXISTS "${APP_ICON}")
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Svg)
    target_link_libraries(Photopass PRIVATE Qt${QT_VERSION_MAJOR}::Svg)
    # Embed the logo in the executable so the window icon works anywhere
    file(WRITE "${CMAKE_BINARY_DIR}/app_icon.qrc"
        "<RCC><qresource prefix=\"/\"><file alias=\"Photopass.svg\">${APP_ICON}</file></qresource></RCC>\n")
    target_sources(Photopass PRIVATE "${CMAKE_BINARY_DIR}/app_icon.qrc")
    target_compile_definitions(Photopass PRIVATE HAS_APP_ICON)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${APP_ICON}")
else()
    message(STATUS "No Photopass.svg in project root - building without a logo")
endif()

# ---- Linux install (used by build-appimage.sh) ----
if(UNIX AND NOT APPLE)
    install(TARGETS Photopass RUNTIME DESTINATION bin)
    install(FILES Photopass.desktop DESTINATION share/applications)
    if(EXISTS "${APP_ICON}")
        install(FILES "${APP_ICON}" DESTINATION share/icons/hicolor/scalable/apps)
    endif()
endif()
