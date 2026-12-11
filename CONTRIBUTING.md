# Contributing to GameBot Camera

Thank you for helping. GameBot Camera has one rule above all others:

> **What is not tested is broken.** Every change to behaviour starts with a failing test.

The project deliberately has very few features. A small feature that always works is worth more
than a large one that sometimes does. Please discuss new features in an issue before writing code.

## Set up the development environment

You need Debian 13 or Ubuntu, CMake 3.31 or newer and Python 3.

```bash
# 1. Build dependencies
sudo apt install -y build-essential cmake ninja-build git \
  libpng-dev libjpeg-dev libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev

# 2. Developer tools, pinned to the versions CI uses
#    (clang-format, clang-tidy, pre-commit, mkdocs-material, gcovr)
python3 -m venv .venv
.venv/bin/pip install -r requirements-dev.txt

# 3. Check formatting automatically before every commit
.venv/bin/pre-commit install
```

For builds that run on the CardputerZero itself, also install the cross compiler with
`sudo apt install crossbuild-essential-arm64`, as described in `docs/install.md`.

## Run the tests

```bash
cmake --workflow --preset linux-x86-64-test        # Debug, with AddressSanitizer and UBSan
cmake --workflow --preset linux-x86-64-test-rel    # Release, the optimised code that ships
cmake --workflow --preset linux-x86-64-test-tsan   # ThreadSanitizer, for code that uses threads
```

All three must pass. While you work, rebuild and rerun only the tests you care about:

```bash
cmake --build --preset linux-x86-64-dbg --target kcam_tests
ctest --preset linux-x86-64-dbg -R "title"         # tests whose name matches "title"
```

Tests live in `tests/`, mirroring `src/` (for example `tests/looks/` tests `src/looks/`).
They use [doctest](https://github.com/doctest/doctest). Each `TEST_CASE` shows up in CTest
under its own name, and one more CTest entry runs the whole app once in the simulator.
Shared helpers are in `tests/support/`: a temporary folder, an environment variable set for one
test, and LVGL with a headless display and a clock you move with `advance()`.
`docs/architecture.md` explains how each layer is tested.

To see which lines the tests run:

```bash
cmake --workflow --preset linux-x86-64-test-coverage
.venv/bin/gcovr -r . build/linux-x86-64-coverage --filter src/ --sort uncovered-number
```

### On the CardputerZero

Device builds compile the same unit tests for ARM, plus contract tests that drive the real camera
(`tests/device/`). Run them on the device with the camera free (no camera app open):

```bash
cmake --preset cp0-cross -DKCAM_BUILD_TESTS=ON
cmake --build --preset cp0-cross-rel --target kcam_tests kcam_device_tests
scp -r build/cp0-cross/tests/Release/kcam_*tests assets pi@<device-ip>:/tmp/
ssh pi@<device-ip> 'KCAM_ASSETS_DIR=/tmp/assets /tmp/kcam_tests && /tmp/kcam_device_tests'
```

The unit tests need the assets (looks and fonts), hence `KCAM_ASSETS_DIR`. To check the whole app on the
device without a keyboard, run it with `KCAM_SCREENSHOT_AND_QUIT=1`, and `KCAM_SCREENSHOT_KEYS` to press keys
first: `6` takes a photo (the screenshot waits until it is saved), `4` opens the gallery.
The device tests also check that the keyboard is found.

To look at a real photo, add `KCAM_SAVE_STILL=/tmp/still.yuv` before
`kcam_device_tests`. Then convert it on your PC with
`magick -size 1640x1232 -depth 8 -sampling-factor 4:2:0 -colorspace sRGB yuv:still.yuv still.png`.
`KCAM_SAVE_PREVIEW=/tmp/frame.rgb565` likewise saves one raw 144 × 108 viewfinder frame
(native little-endian RGB565).

### The test-driven workflow

1. **Red.** Write the smallest test that describes the behaviour, run it and watch it fail.
   A test that has never failed has not proved anything.
2. **Green.** Write the simplest code that makes it pass.
3. **Refactor.** Clean up with the tests green, then run the formatter and the linter.

Test behaviour through public functions. Do not test private helpers directly.
Never weaken or delete a test to make a change pass. To check that a test really guards
something, break that line of code on purpose: at least one test must fail.

## Code style

| Tool | What it does | How to run it |
| --- | --- | --- |
| clang-format | Formatting, using the style of the official CardputerZero Camera app | `.venv/bin/pre-commit run --all-files` |
| clang-tidy | Static analysis; every warning is an error | see below |
| Compiler | `-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror` | always on |

To capture the simulator screen (for example for documentation), run
`SDL_RENDER_VSYNC=0 KCAM_SCREENSHOT_AND_QUIT=1 ./build/linux-x86-64/Debug/gbcam`
(without `SDL_RENDER_VSYNC=0` the capture can wait forever while the PC screen is off or locked). It saves a 320×170 PNG
to `~/Pictures/Screenshots` and exits. In the simulator window, the PC keys 4 to 8 and Esc are
the same keys, F1 is Fn+H (help) and F12 is Fn+J (screenshot). Add `KCAM_SCREENSHOT_KEYS=<keys>` to press keys 4 to 8 first,
for example `77` for two looks forward or `47` for the second photo in the gallery. The store screenshots in `docs/assets/screenshots/` are made this way.

Run clang-tidy as part of the build:

```bash
cmake --preset linux-x86-64 -DKCAM_CLANG_TIDY=ON
cmake --build --preset linux-x86-64-dbg --target kcam_tests
cmake --preset linux-x86-64 -DKCAM_CLANG_TIDY=OFF   # back to fast builds
```

The camera driver and the device tests only build for the CardputerZero. Check them with the
cross build's compile database:

```bash
cmake --build --preset cp0-cross-rel
.venv/bin/clang-tidy -p build/cp0-cross --extra-arg=--target=aarch64-linux-gnu \
  src/camera/libcamera_backend.cpp tests/device/*.cpp
```

Conventions:

- C++17, names in `lower_case`, types in `CamelCase`, constants in `UPPER_CASE`.
- Randomness is passed in as a generator, never created inside logic. Tests seed it with a
  constant so they are reproducible; `tests/.clang-tidy` allows exactly that, and nothing else.
- Each folder of `src/` is one layer; a layer only uses the layers above it
  (`docs/architecture.md`). Include files by their path from `src/`.
- Logic that needs no screen or hardware goes in a plain C++ library such as `src/looks/`:
  no LVGL, no globals, no exceptions for expected errors (return a result instead).
- Decisions belong in view models, which the tests drive directly; widgets only show subjects.
- Anything that touches the system (files under `/sys`, the clock, the camera, the keyboard)
  is passed in, so tests can replace it. Without a camera the app says so, never fakes it.
- Every target, old or new, is held to the same rules; there is no "template code" exception.

## Documentation

```bash
.venv/bin/mkdocs serve           # live preview at http://127.0.0.1:8000
.venv/bin/mkdocs build --strict  # what CI runs; broken links fail the build
```

If a change is visible to users, update the documentation in the same pull request.

## Submit a pull request

1. Open an issue first for anything bigger than a small fix, so we can agree on the approach.
2. Create a branch from `main`: one feature or fix per branch.
3. Commit in small steps, with messages in the imperative mood, such as "Reject 1D LUTs".
4. Before pushing, make sure the three test workflows, `pre-commit run --all-files` and
   `mkdocs build --strict` pass.
5. Open the pull request and fill in the template. CI runs the same checks on every push.

A pull request is merged when CI is green, it has tests for every behaviour it changes, and the
documentation matches the code.

## Report a bug or ask a question

Use the issue tracker and choose **Bug report** or **Feature request**. For a bug, include what
you did, what you expected, what happened, and the output of the app if you have it.
