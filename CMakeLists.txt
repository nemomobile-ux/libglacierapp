cmake_minimum_required(VERSION 3.10.0)

# Optionally, you can set default values if PROJECT_VERSION is not provided
if(NOT PROJECT_VERSION)
    set(PROJECT_VERSION "1.2" CACHE STRING "Default project version")
endif()


project(glacierapp
    VERSION ${PROJECT_VERSION}
    DESCRIPTION "Glacier applications wrapper library")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/modules")

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

option(BUILD_EXAMPLES "Build the example projects" OFF)
option(BUILD_TESTS "Build the tests" OFF)

include(FindPkgConfig)
include(FeatureSummary)
include(GNUInstallDirs)

set(QT_MIN_VERSION "6.0.0")
find_package(Qt6 COMPONENTS Core DBus Gui Qml Quick REQUIRED)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "/usr" CACHE PATH "..." FORCE)
endif()

find_package(PkgConfig)
pkg_check_modules(MLITE6 mlite6 IMPORTED_TARGET)
# Note: no IMPORTED_TARGET here - the .pc also carries -pie -rdynamic
# link options meant for applications, which must not leak into the
# shared library link line. Only the libraries are used explicitly.
pkg_check_modules(MDECLARATIVE qdeclarative6-boostable)

if(MLITE6_FOUND)
    set_property(GLOBAL APPEND PROPERTY PACKAGES_FOUND mlite6)
else()
    set_property(GLOBAL APPEND PROPERTY PACKAGES_NOT_FOUND mlite6)
endif()

if(MDECLARATIVE_FOUND)
    set_property(GLOBAL APPEND PROPERTY PACKAGES_FOUND qdeclarative6-boostable)
else()
    set_property(GLOBAL APPEND PROPERTY PACKAGES_NOT_FOUND qdeclarative6-boostable)
endif()

add_subdirectory(src)

if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

configure_file(config.h.in ${CMAKE_CURRENT_BINARY_DIR}/config.h @ONLY)

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
