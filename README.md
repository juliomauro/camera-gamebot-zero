<p align="center">
  <img src="assets/images/gamebot-camera-logo.png" alt="GameBot Camera" width="280">
</p>

<p align="center">
  <img src="docs/assets/screenshots/gbcam-viewfinder-dmg.png" alt="GameBot Camera viewfinder in the DMG palette" width="320">
  <img src="docs/assets/screenshots/gbcam-gallery.png" alt="GameBot Camera gallery with a framed photo" width="320">
</p>

<p align="center">
  <strong>A Game Boy Camera for the M5Stack CardputerZero.</strong><br>
  The whole screen is a live, dithered viewfinder — what you see is what you get.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/version-0.1.0-9BBC0F?style=flat-square" alt="Version 0.1.0">
  <img src="https://img.shields.io/badge/license-MIT-306230?style=flat-square" alt="License: MIT">
  <img src="https://img.shields.io/badge/C%2B%2B-17-0F380F?style=flat-square" alt="C++17">
  <img src="https://img.shields.io/badge/tests-test--driven-8BAC0F?style=flat-square" alt="Test-driven">
</p>

---

## What does this project do?

GameBot Camera turns the CardputerZero into a Game Boy Camera: 128 × 112, four tones, ordered
Bayer 4×4 dithering, the classic print frame.

- **Live Game Boy viewfinder** fills the whole 320 × 170 screen, already dithered into the
  current palette, so the preview matches the photo you get.
- **A crop guide** marks the 8:7 region that becomes the picture.
- **Seven palettes**, shown live: DMG green, Green, Pocket, Gray, Amber, Ice, and a posterized
  **Color** mode that keeps the real colours, just pixelated.
- **The classic print frame** (`M5STACK` / `Cardputer Zero`), which you can switch off.
- **Video**: record an MP4 in the same Game Boy look, with `R`.
- **Gallery**: your photos, newest first, full screen if you like, with a delete that asks first.

| Key | Camera | Gallery |
| --- | --- | --- |
| `4` | Open the gallery | Back to the camera |
| `5` / `7` | Previous / next palette | Newer / older photo |
| `6` | Take a photo | Full screen |
| `8` | Caption on / off | Delete the photo (press `8` again to confirm) |
| `R` | Record a video (press `R` again to stop) | &mdash; |
| `ESC` | Hold to exit | Back to the camera, or cancel a delete |

Photos and videos go to `~/Pictures/GBCam`. Nothing leaves the device: no network, no account.

## Palettes

Each palette dithers the same photo a different way:

<p align="center">
  <img src="docs/assets/samples/sample_dmg.png" alt="DMG palette" width="130">
  <img src="docs/assets/samples/sample_bgb.png" alt="Green palette" width="130">
  <img src="docs/assets/samples/sample_pocket.png" alt="Pocket palette" width="130">
  <img src="docs/assets/samples/sample_gray.png" alt="Gray palette" width="130">
  <img src="docs/assets/samples/sample_amber.png" alt="Amber palette" width="130">
  <img src="docs/assets/samples/sample_ice.png" alt="Ice palette" width="130">
  <img src="docs/assets/samples/sample_color.png" alt="Color palette" width="130">
</p>

## How do I install it?

| You want to… | Do this |
| --- | --- |
| Use it on the CardputerZero | Install from the App Store (share code `GBCA`) once published, or build the package: see [Install](docs/install.md) |
| Try it on your PC | Build the desktop simulator, see [Quick start](#quick-start) |

## Quick start

On Debian 13 or Ubuntu with CMake 3.31 or newer:

```bash
sudo apt install -y build-essential cmake ninja-build git \
  libpng-dev libjpeg-dev libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev

git clone https://github.com/juliomauro/camera-gamebot-zero.git && cd camera-gamebot-zero

cmake --workflow --preset linux-x86-64-test   # build and run the tests
./build/linux-x86-64/Debug/gbcam                  # the 320×170 screen in a window
```

The simulator has no camera: its viewfinder shows a generated scene marked SIMULATION.

## Documentation

Built with [Material for MkDocs](https://squidfunk.github.io/mkdocs-material/):
`.venv/bin/mkdocs serve` (after the setup in [CONTRIBUTING.md](CONTRIBUTING.md)).

| Page | What you will find |
| --- | --- |
| [Using GameBot Camera](docs/usage.md) | The screen, the keys, where photos go |
| [Install](docs/install.md) | On the device and in the simulator |
| [Design](docs/design.md) | The Game Boy render, palettes and technical decisions |
| [Architecture](docs/architecture.md) | The layers, how a key press travels, how each part is tested |
| [Changelog](CHANGELOG.md) | What changed in each version |

## Contributing

Contributions are welcome, as long as they arrive with their tests.
[CONTRIBUTING.md](CONTRIBUTING.md) explains the tools, the test-driven workflow, the code
style and how to open a pull request. Use the issue tracker for bugs and ideas.

## Credits and license

GameBot Camera is released under the [MIT License](LICENSE).

- Built on **[Keychain Camera](https://github.com/StealthGuy/keychain-camera-cardputerzero)** by
  StealthGuy (MIT): its libcamera capture, LVGL app shell and Debian packaging are reused here,
  with the camera look rewritten as a dedicated Game Boy render path.
- Started from the [CardputerZero application template](https://github.com/CardputerZero/template)
  by M5Stack (MIT).
- Icons: [Phosphor](https://phosphoricons.com) (MIT).
- Sound playback: [miniaudio](https://miniaud.io) (public domain or MIT-0).
- GameBot Camera is an independent project. It is not affiliated with M5Stack, Nintendo, or the
  Game Boy brand.
