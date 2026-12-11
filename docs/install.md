# Install

Once published, install GameBot Camera from the CardputerZero App Store (share code `GBCA`).
You can also build it from source.

## Desktop simulator

The simulator shows the 320×170 CardputerZero screen in a window on your PC. Use it to try the
interface and to develop. It cannot use a camera.

On Debian 13 or Ubuntu with CMake 3.31 or newer:

```bash
sudo apt install -y build-essential cmake ninja-build git \
  libpng-dev libjpeg-dev libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev

cmake --workflow --preset linux-x86-64-test   # build and run the unit tests
./build/linux-x86-64/Debug/gbcam         # start the simulator
```

The first configure downloads LVGL 9.5, doctest and miniaudio. The PC keys `4` to `8` and `Esc`
are the CardputerZero's keys; `F1` stands for `Fn`+`H` (help) and `F12` for `Fn`+`J` (screenshot).

## On the CardputerZero

The device build cross-compiles on your PC and produces a Debian package:

```bash
sudo apt install crossbuild-essential-arm64   # once
cmake --workflow --preset cp0-cross-package   # creates dist/GBCam_0.1.0_rev1_arm64.deb
```

Copy the package to the CardputerZero and install it:

```bash
REMOTE_USER=pi REMOTE_HOST=<device-ip> ./deploy.sh   # copies the newest package to the device

# on the CardputerZero
sudo apt install ./GBCam_<version>_rev1_arm64.deb
```

GameBot Camera then appears in the launcher. The package depends on `libcamera0.7` and
`libcamera-ipa`, which the CardputerZero image already has. To remove it, run
`sudo apt remove gbcam`; your photos and looks in your home folder stay.
