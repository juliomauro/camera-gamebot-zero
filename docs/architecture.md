# Architecture

GameBot Camera is a few small libraries in layers. Each one only uses the layers above it in this
table, so every part can be built and tested on its own.

| Layer | Folder | What it does | Knows about |
| --- | --- | --- | --- |
| Looks, camera, logger | `src/looks/`, `src/camera/`, `src/logger/` | `.cube` looks, the camera session, log lines | plain C++ |
| Photo, UI logic | `src/photo/`, `src/ui/` | JPEG files, the album, which look and which photo are current | the above |
| View models | `src/viewmodel/`, `src/reactive/` | what each page shows and what every key does | LVGL subjects only |
| Platform | `src/platform/` | asset files and fonts, keyboard, battery and network, screenshots | Linux, LVGL |
| View | `src/view/` | screens and widgets | everything above |
| App | `src/app/`, `src/main.cpp` | puts it all together; the desktop simulator | everything |

Files include each other by their path from `src/`, for example `#include "looks/cube_lut.h"`.
The libraries and their sources are listed in `src/CMakeLists.txt`; third-party code is set up in
`cmake/dependencies.cmake`.

## What happens when a key is pressed

```text
keyboard ──► KeyInput (evdev, device)  ─┐
PC keys  ──► DesktopSimulator (SDL)    ─┴─► KeyRouter ──► AppViewModel::key(key, action)
                                            press / hold         │
                                            (700 ms) / release   ├─► CameraViewModel::press
                                                                 ├─► GalleryViewModel::press
                                                                 └─► page, help, notice, quit
                                                                       │ (LVGL subjects)
widgets and screens observe the subjects and redraw ◄──────────────────┘
ScreenManager swaps the screen when the page changes
```

Every rule about keys lives in `AppViewModel::key` and the two page view models, and the tests in
`tests/viewmodel/` check them. Widgets never decide anything: they show subjects.

## What happens when a photo is taken

`CameraViewModel` asks its photo handler for the photo with the current look. `CameraLink` (the
handler) takes a still from the camera session on its own thread, applies the look and saves the
JPEG. The camera screen polls about 30 times a second and shows "Saved" or the error. Without a
camera there is no handler, and the page says "No camera".

## Adding something

- **A key action**: add a test in `tests/viewmodel/`, then handle the key in the page's view model
  (`press`) or, for a key that works on every page, in `AppViewModel::key`. Update the icon in
  `src/view/widgets/key_bar.cpp` and the row in `src/view/widgets/help_card.cpp`.
- **A page**: a view model in `src/viewmodel/`, a value in `Page`, a screen derived from
  `view::PageScreen`, and a case in `ScreenManager::show_page_`.
- **A widget**: a class in `src/view/widgets/` that builds its objects in its constructor and
  observes subjects with `lv_subject_add_observer_obj`, so the observers go with the objects.
  Widgets that outlive screens (on `lv_layer_top()`) own their root object in a `view::Object`.
- **A colour**: add it to `view::color::Scheme` in both modes; `tests/view/test_palette.cpp`
  checks text contrast.

## How it is tested

| What | How |
| --- | --- |
| Logic | Plain unit tests, no screen |
| View models | Real LVGL subjects, no display |
| Widgets and screens | A headless LVGL display and a test clock (`tests/support/lvgl_test.h`) that only moves when a test calls `advance()` |
| Camera | A scripted fake camera (`tests/camera/fake_camera_backend.h`); the photo buffer layout as plain code; the real camera in `tests/device/` |
| Keyboard | Real evdev events written into a pipe; finding the keyboard itself in `tests/device/` |
| Battery and network | A made-up `/sys` and `/proc` in a temporary folder |
| Simulator | SDL's `dummy` video driver and real SDL events |
| The whole app | The real program, run once by CTest with a photo and keys, which must exit cleanly |

The audio of the shutter sound is the only thing checked by ear, on the device.

### What the tests do not reach, and why

About 96% of the lines run in the PC tests (`cmake --workflow --preset linux-x86-64-test-coverage`;
CI fails below 90%). The rest is one of these, on purpose:

| Lines | Why they are not run on the PC |
| --- | --- |
| Closing braces, `default:` of a lambda, `= default` destructors | gcov counts them, but there is nothing to run |
| The keyboard's ioctl and the reading of a real keyboard | need a real keyboard; `tests/device/` finds it on the CardputerZero |
| The libcamera backend | needs the camera; its 10 contract tests run on the CardputerZero |
| Writing to a folder that cannot be written to | the test skips itself when run as root (CI's container), which ignores permissions |
| libpng and libjpeg failing to start, LVGL out of memory, SDL without a screen | cannot be caused from a test |
| The shutter sound playing, or not finding an audio device | depends on the machine: one of the two runs on any given PC |
| The CardputerZero's screen in `app.cpp` | the PC runs the simulator instead |

## Build options

| Option | Default | Meaning |
| --- | --- | --- |
| `USE_DESKTOP` | `ON` | the desktop simulator; `OFF` builds for the CardputerZero (the `cp0-cross` preset) |
| `KCAM_BUILD_TESTS` | `ON` | the tests; device builds also get `kcam_device_tests` |
| `KCAM_SANITIZE` | `ON` on desktop | AddressSanitizer and UBSan in Debug builds |
| `KCAM_CLANG_TIDY` | `OFF` | run clang-tidy while compiling |
| `APP_CONFIG_FILE` | `config/gbcam.conf` (desktop), `/etc/gbcam.conf` (device) | default settings |
| `APP_FRAMEBUFFER_DEVICE` | `/dev/fb0` | the CardputerZero's screen |
