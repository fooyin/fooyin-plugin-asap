cmake_minimum_required(VERSION 3.19)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

project(
    asap
    VERSION 1.0.0
    DESCRIPTION "ASAP plugin for fooyin"
    HOMEPAGE_URL "https://github.com/fooyin/fooyin-plugin-asap"
    LANGUAGES C CXX
)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

option(BUILD_PLUGIN_BUNDLE "Enable the package_plugin target" OFF)

find_package(Fooyin REQUIRED)

include(ASAP)

create_fooyin_plugin(
    asap
    JSON_IN src/asap.json.in
    DEPENDS #
        Fooyin::Core
        Fooyin::Gui
        ASAP::ASAP
    SOURCES #
        src/asapinput.cpp
        src/asapinput.h
        src/asapplugin.cpp
        src/asapplugin.h
        src/asapsettings.cpp
        src/asapsettings.h
)

target_compile_features(asap PRIVATE cxx_std_23)

if(BUILD_PLUGIN_BUNDLE)
    configure_file("${ASAP_SOURCE_DIR}/COPYING" asap.txt COPYONLY)
    create_fooyin_plugin_bundle(
        asap
        NAME fooyin-asap
        FILES COPYING README.md
        LICENSE_FILES "${CMAKE_CURRENT_BINARY_DIR}/asap.txt"
    )
endif()
