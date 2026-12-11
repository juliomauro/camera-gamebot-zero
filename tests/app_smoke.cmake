# Runs the real app once, as a user would: next look, gallery, full screen, older photo. It
# must remember the look, save one screenshot and exit cleanly.
#
# cmake -DAPP=<keychain-camera> -DWORK=<empty folder> -DPHOTO=<a JPEG> -P app_smoke.cmake

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/Pictures/KeychainCamera")
file(COPY_FILE "${PHOTO}" "${WORK}/Pictures/KeychainCamera/KC_20261129_120000.jpg")
file(WRITE "${WORK}/.config/keychain-camera/looks/broken.cube" "LUT_3D_SIZE 2\n0 0\n")  # skipped

execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env
        HOME=${WORK} XDG_CONFIG_HOME=${WORK}/.config
        SDL_VIDEODRIVER=dummy SDL_RENDER_VSYNC=0
        KCAM_SCREENSHOT_AND_QUIT=1 KCAM_SCREENSHOT_KEYS=7467
        "${APP}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE output
    TIMEOUT 60
)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "keychain-camera exited with ${result}:\n${output}")
endif()
file(GLOB shots "${WORK}/Pictures/Screenshots/kcam_*.png")
list(LENGTH shots count)
if(NOT count EQUAL 1)
    message(FATAL_ERROR "expected one screenshot, found ${count}:\n${output}")
endif()
if(NOT EXISTS "${WORK}/.config/keychain-camera/last_look")
    message(FATAL_ERROR "the look was not remembered:\n${output}")
endif()
if(NOT output MATCHES "look skipped: [^\n]*broken.cube")
    message(FATAL_ERROR "the broken look was not reported:\n${output}")
endif()
if(output MATCHES "ERROR|runtime error|Sanitizer")
    message(FATAL_ERROR "errors in the log:\n${output}")
endif()
