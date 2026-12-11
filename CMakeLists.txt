# SPDX-License-Identifier: MIT
#
# Keychain Camera. Presets in CMakePresets.json; the libraries are listed in src/CMakeLists.txt.

cmake_minimum_required(VERSION 3.31)
project(gbcam VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(USE_DESKTOP "Build the desktop simulator instead of the CardputerZero app" ON)
option(KCAM_BUILD_TESTS "Build the tests (device builds also get the camera contract tests)" ON)
set(APP_NAME "${PROJECT_NAME}" CACHE STRING "Folder name of the installed files under /usr/share")
set(APP_FRAMEBUFFER_DEVICE "/dev/fb0" CACHE STRING "The CardputerZero's screen")
if(USE_DESKTOP)
    set(APP_CONFIG_FILE "${PROJECT_SOURCE_DIR}/config/gbcam.conf" CACHE FILEPATH "Default settings")
else()
    set(APP_CONFIG_FILE "/etc/gbcam.conf" CACHE FILEPATH "Default settings")
endif()

include(cmake/dependencies.cmake)
include(cmake/kcam-quality.cmake)
add_subdirectory(src)

if(KCAM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

include(cmake/cm0-package.cmake)
