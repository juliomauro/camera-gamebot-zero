# Changelog

All notable changes to GameBot Camera. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and versions follow
[Semantic Versioning](https://semver.org/).

## [0.2.0] - 2026-12-12

### Added

- Video recording: `R` records an MP4 (H.264) with the current look applied to every frame, no
  audio, stopping on a second `R` or after 30 seconds; a red dot and a `REC m:ss` timer show while
  it records. Each video is saved next to a poster still in `~/Pictures/GBCam`, and the gallery
  marks the poster with a `VIDEO` tag.
- A dedicated `R` key for recording, alongside the existing `4`/`5`/`6`/`7`/`8` keys.

### Fixed

- Camera on the device: the app now links libcamera 0.8 to match the device's version-locked 0.8
  IPA, so it starts and the camera initialises (older builds failed with "libcamera.so.0.7:
  cannot open" or "Failed to load a suitable IPA").

### Changed

- The CI cross-build provisions libcamera 0.8 into the BSP sysroot before building, so released
  `.deb`s link the version the device runs.

## [0.1.0] - unreleased

First version.

### Added

- Camera screen: live viewfinder with the current look applied, look name and position.
- Keys `4` gallery, `5`/`7` previous/next look, `6` take a photo, `8` surprise look; hold `ESC` to exit.
- Gallery of the photos taken, newest first, browsed with `5`/`7`; `6` shows a photo full
  screen; `8` twice deletes it.
- A 2000s pocket-camera shutter sound (beep-beep, click-clack) for each photo.
- 2 MP photos (1640 × 1232, full sensor field) saved as JPEG with the look in
  `~/Pictures/GBCam`, without blocking the screen.
- The look in use is remembered and comes back the next time the app starts.
- Five built-in looks: Warm Afternoon, Cool Morning, Mono, Faded Print, Pop.
- Your own 3D `.cube` looks from `~/.config/gbcam/looks`; broken files are skipped
  and logged.
- Washi, sumi and rainbow theme in light and dark mode, with text contrast checked by tests.

### Fixed

- Holding ESC in the gallery now exits, as it does on the camera.
- Pressing 8 while a photo is being taken no longer says "No looks".
- "Saved" no longer stays on screen after you pick another look.
- The same notice twice in a row (such as "No screenshot") now shows both times.
- The help footer, the keys in the help and the notice edges were too faint in light mode.

### Changed

- The code is organised in layers (looks and camera, photo and UI logic, view models, platform,
  view, app) with every key rule in one tested place; see `docs/architecture.md`.
- The desktop simulator uses the PC keyboard: 4 to 8, Esc, F1 for help and F12 for a screenshot.
