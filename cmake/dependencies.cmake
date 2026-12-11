# Third-party code: LVGL from source, the image and font libraries LVGL needs, fmt (logger),
# miniaudio (shutter sound) and, on the device, libcamera.
#
# Desktop builds take the libraries from the system. Device builds take them from the
# CardputerZero BSP sysroot only, so nothing from the build machine leaks in.

include(FetchContent)

# LVGL, configured by src/config/lv_conf.h.
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(LV_BUILD_CONF_PATH "${PROJECT_SOURCE_DIR}/src/config/lv_conf.h" CACHE PATH "" FORCE)
FetchContent_Declare(lvgl
    GIT_REPOSITORY https://github.com/lvgl/lvgl.git
    GIT_TAG        v9.5.0
    GIT_SHALLOW    TRUE
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(lvgl)

find_package(Threads REQUIRED)

if(USE_DESKTOP)
    find_package(PNG REQUIRED)
    find_package(JPEG REQUIRED)
    find_package(Freetype REQUIRED)
    find_package(ZLIB REQUIRED)
    find_package(SDL2 CONFIG REQUIRED)
    find_package(fmt CONFIG REQUIRED)
    add_library(kcam::jpeg ALIAS JPEG::JPEG)
    add_library(kcam::png ALIAS PNG::PNG)
    target_link_libraries(lvgl PUBLIC ZLIB::ZLIB PNG::PNG JPEG::JPEG Freetype::Freetype SDL2::SDL2)
    target_compile_definitions(lvgl PUBLIC USE_DESKTOP=1)
else()
    if(NOT CM0_SDK_ROOT OR NOT EXISTS "${CM0_SDK_ROOT}")
        message(FATAL_ERROR "CM0 SDK sysroot not found: configure with the cp0-cross preset, "
                            "or set -DCM0_SDK_ROOT=<sysroot>.")
    endif()
    if(CMAKE_SYSROOT)
        set(CM0_SYSROOT "${CMAKE_SYSROOT}")
    else()
        set(CM0_SYSROOT "${CM0_SDK_ROOT}")
    endif()
    set(CM0_MULTIARCH "aarch64-linux-gnu")

    # cm0_library(<target> HEADER <file> [HEADER_DIRS <dir>...] NAMES <name>...)
    # An imported library found in the sysroot, or a clear error naming what is missing.
    function(cm0_library target)
        cmake_parse_arguments(ARG "" "HEADER" "HEADER_DIRS;NAMES" ${ARGN})
        find_path(${target}_INCLUDE ${ARG_HEADER} NO_DEFAULT_PATH
            HINTS ${ARG_HEADER_DIRS} "${CM0_SYSROOT}/usr/include")
        find_library(${target}_LIBRARY NAMES ${ARG_NAMES} NO_DEFAULT_PATH
            HINTS "${CM0_SYSROOT}/usr/lib/${CM0_MULTIARCH}" "${CM0_SYSROOT}/lib/${CM0_MULTIARCH}")
        if(NOT ${target}_INCLUDE OR NOT ${target}_LIBRARY)
            message(FATAL_ERROR "${target} (${ARG_HEADER}) is missing from the sysroot ${CM0_SYSROOT}")
        endif()
        add_library(${target} UNKNOWN IMPORTED GLOBAL)
        set_target_properties(${target} PROPERTIES
            IMPORTED_LOCATION "${${target}_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${${target}_INCLUDE}")
    endfunction()

    cm0_library(cm0_zlib HEADER zlib.h NAMES z)
    cm0_library(cm0_png HEADER png.h HEADER_DIRS "${CM0_SYSROOT}/usr/include/libpng16" NAMES png16)
    cm0_library(cm0_jpeg HEADER jpeglib.h NAMES jpeg)
    cm0_library(cm0_freetype HEADER ft2build.h HEADER_DIRS "${CM0_SYSROOT}/usr/include/freetype2" NAMES freetype)
    cm0_library(cm0_camera HEADER libcamera/camera.h
        HEADER_DIRS "${CM0_SYSROOT}/usr/include/libcamera" NAMES camera)
    cm0_library(cm0_camera_base HEADER libcamera/camera.h
        HEADER_DIRS "${CM0_SYSROOT}/usr/include/libcamera" NAMES camera-base)
    set_target_properties(cm0_png PROPERTIES INTERFACE_LINK_LIBRARIES cm0_zlib)
    set_target_properties(cm0_freetype PROPERTIES INTERFACE_LINK_LIBRARIES "cm0_png;cm0_zlib")
    add_library(kcam::jpeg ALIAS cm0_jpeg)
    add_library(kcam::png ALIAS cm0_png)

    # fmt is not in the BSP: build it from source.
    FetchContent_Declare(fmt
        GIT_REPOSITORY https://github.com/fmtlib/fmt.git
        GIT_TAG        10.1.1
        GIT_SHALLOW    TRUE
    )
    set(FMT_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(fmt)
    target_include_directories(fmt SYSTEM BEFORE PRIVATE "${CM0_SYSROOT}/usr/include/${CM0_MULTIARCH}")

    target_link_libraries(lvgl PUBLIC cm0_freetype cm0_png cm0_jpeg cm0_zlib Threads::Threads m)
    target_include_directories(lvgl SYSTEM PUBLIC "${CM0_SYSROOT}/usr/include/${CM0_MULTIARCH}")
    target_compile_definitions(lvgl PUBLIC USE_DESKTOP=0)
    if(CMAKE_C_COMPILER_ID STREQUAL "GNU" AND CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL 15.0)
        target_compile_options(lvgl PRIVATE -Wno-stringop-overflow)  # LVGL 9.5 on GCC 15
    endif()
endif()

# miniaudio (public domain or MIT-0) plays the shutter sound, as the CardputerZero guidance
# recommends. Only its single source file is built, with PulseAudio (PipeWire on the device)
# and ALSA, both loaded at run time, and without the decoders and encoders it does not need.
FetchContent_Declare(miniaudio
    GIT_REPOSITORY https://github.com/mackron/miniaudio.git
    GIT_TAG        0.11.26
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  do-not-build-its-cmake-project
)
FetchContent_MakeAvailable(miniaudio)
add_library(miniaudio STATIC "${miniaudio_SOURCE_DIR}/miniaudio.c")
target_include_directories(miniaudio SYSTEM PUBLIC "${miniaudio_SOURCE_DIR}")
target_compile_definitions(miniaudio PUBLIC
    MA_ENABLE_ONLY_SPECIFIC_BACKENDS MA_ENABLE_PULSEAUDIO MA_ENABLE_ALSA
    MA_NO_FLAC MA_NO_MP3 MA_NO_ENCODING
)
target_link_libraries(miniaudio PUBLIC Threads::Threads ${CMAKE_DL_LIBS} m)
