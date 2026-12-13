# SPDX-License-Identifier: MIT
#
# Keychain Camera in layers, each a library that only uses the ones above it:
#
#   looks, camera, logger     colour looks, camera sessions, logging: plain C++
#   photo, ui                 photo files and pure screen logic
#   viewmodel                 what each page shows and what the keys do (LVGL subjects)
#   platform                  assets and fonts, keyboard, device status, screenshots
#   view                      screens and widgets
#   app                       puts it all together; the executable is main.cpp
#
# Every file includes others by their path from this folder, e.g. "looks/cube_lut.h".

# kcam_library(<name> <source>... [LINKS <target>...])
function(kcam_library name)
    cmake_parse_arguments(ARG "" "" "LINKS" ${ARGN})
    add_library(kcam_${name} STATIC ${ARG_UNPARSED_ARGUMENTS})
    target_include_directories(kcam_${name} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(kcam_${name} PUBLIC ${ARG_LINKS})
    kcam_strict(kcam_${name})
endfunction()

kcam_library(looks
    looks/apply_lut.cpp
    looks/colour.cpp
    looks/cube_lut.cpp
    looks/last_look.cpp
    looks/look_library.cpp
    looks/preview_table.cpp
    looks/surprise.cpp
)
kcam_library(camera
    camera/camera_session.cpp
    camera/i420_layout.cpp
    camera/latest_frame.cpp
    LINKS Threads::Threads
)
kcam_library(logger logger/logger.cpp LINKS fmt::fmt)
kcam_library(gb
    gb/gb_render.cpp
)
kcam_library(video
    video/recorder.cpp
    video/subprocess_sink.cpp
    LINKS kcam_camera kcam_gb Threads::Threads
)
kcam_library(photo
    photo/album.cpp
    photo/photo.cpp
    LINKS kcam_looks kcam_camera kcam_gb kcam::jpeg
)
kcam_library(ui
    ui/camera_model.cpp
    ui/gallery.cpp
    ui/test_scene.cpp
    ui/viewfinder.cpp
    LINKS kcam_looks kcam_camera
)
kcam_library(viewmodel
    reactive/subjects.cpp
    viewmodel/app_viewmodel.cpp
    viewmodel/camera_viewmodel.cpp
    viewmodel/gallery_viewmodel.cpp
    LINKS lvgl kcam_ui kcam_photo
)
kcam_library(platform
    platform/assets.cpp
    platform/clock.cpp
    platform/device_status.cpp
    platform/key_input.cpp
    platform/screenshot.cpp
    LINKS lvgl kcam_logger kcam_photo kcam::png
)
target_compile_definitions(kcam_platform PRIVATE
    APP_NAME="${APP_NAME}"
    APP_SOURCE_ASSETS_ROOT="${PROJECT_SOURCE_DIR}/assets"
)
kcam_library(view
    view/theme.cpp
    view/screens/camera_screen.cpp
    view/screens/gallery_screen.cpp
    view/screens/page_screen.cpp
    view/widgets/help_card.cpp
    view/widgets/key_bar.cpp
    view/widgets/notice_bar.cpp
    view/widgets/rgb565_image.cpp
    view/widgets/title_bar.cpp
    LINKS kcam_viewmodel kcam_platform
)
kcam_library(app
    app/app.cpp
    app/camera_link.cpp
    app/key_router.cpp
    app/screen_manager.cpp
    app/shutter_sound.cpp
    app/startup.cpp
    $<$<BOOL:${USE_DESKTOP}>:app/desktop_simulator.cpp>
    LINKS kcam_view kcam_video miniaudio
)
target_compile_definitions(kcam_app PRIVATE
    APP_CONFIG_FILE="${APP_CONFIG_FILE}"
    APP_FRAMEBUFFER_DEVICE="${APP_FRAMEBUFFER_DEVICE}"
    # The device encodes H.264 in hardware (h264_v4l2m2m); the simulator uses libx264.
    $<$<NOT:$<BOOL:${USE_DESKTOP}>>:KCAM_VIDEO_HARDWARE>
)

if(NOT USE_DESKTOP)
    # The real camera exists only on the device; tests use a fake one.
    kcam_library(camera_libcamera
        camera/libcamera_backend.cpp
        LINKS kcam_camera kcam_photo cm0_camera cm0_camera_base
    )
    # libcamera 0.8 public headers use std::span, so this TU needs C++20 (the rest stay C++17).
    set_target_properties(kcam_camera_libcamera PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
    # The device's libcamera (0.8, Raspberry Pi) has FrameMetadata::FrameStartup.
    if(EXISTS "${CM0_SYSROOT}/usr/include/libcamera/libcamera/framebuffer.h")
        file(READ "${CM0_SYSROOT}/usr/include/libcamera/libcamera/framebuffer.h" _fb_hdr)
        if(_fb_hdr MATCHES "FrameStartup")
            target_compile_definitions(kcam_camera_libcamera PRIVATE KCAM_LIBCAMERA_HAS_FRAME_STARTUP)
        endif()
    endif()
    target_link_libraries(kcam_app PUBLIC kcam_camera_libcamera)
endif()

add_executable(${PROJECT_NAME} main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE kcam_app)
if(NOT USE_DESKTOP)
    # libcamera -> libpisp -> boost is a runtime chain fully present on the device; we only
    # reference libcamera's own symbols here, so let the transitive ones resolve at load time.
    target_link_options(${PROJECT_NAME} PRIVATE -Wl,--allow-shlib-undefined)
endif()
# build/<preset>/<config>/gbcam, where the documentation says it is.
set_target_properties(${PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
kcam_strict(${PROJECT_NAME})
