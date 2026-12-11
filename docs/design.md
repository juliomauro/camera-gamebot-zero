# Design

## Principles

1. **Few features, done perfectly.** Every feature has tests, and anything not on the
   [roadmap](roadmap.md) waits for a discussion.
2. **Never freeze, never lie.** If something fails, say what and where. The app never hangs,
   and it never pretends hardware works when it does not.
3. **Simple graphics.** Flat shapes, two neutral colours and one rainbow. No textures, gradients or
   skeuomorphic camera dials.

## Colours

The identity mixes Japanese paper and ink with the rainbow stripes of 1970s and 1980s instant and
pocket cameras. These are generic retro colours. GameBot Camera uses no logos, names or trade dress
of real camera or film brands.

| Swatch | Name | Hex | Use |
| --- | --- | --- | --- |
| <span class="kc-swatch" style="background:#F5EFE3"></span> | Washi (paper) | `#F5EFE3` | Light background |
| <span class="kc-swatch" style="background:#1E1C1A"></span> | Sumi (ink) | `#1E1C1A` | Text, camera body, dark background |
| <span class="kc-swatch" style="background:#E63B2E"></span> | Aka (red) | `#E63B2E` | Ribbon, shutter, errors |
| <span class="kc-swatch" style="background:#F39237"></span> | Daidai (orange) | `#F39237` | Ribbon |
| <span class="kc-swatch" style="background:#F7C844"></span> | Kiiro (yellow) | `#F7C844` | Ribbon, focus highlight in dark mode |
| <span class="kc-swatch" style="background:#43A35B"></span> | Midori (green) | `#43A35B` | Ribbon, success |
| <span class="kc-swatch" style="background:#2C7FB8"></span> | Ao (blue) | `#2C7FB8` | Ribbon, lens |

The rainbow ribbon is the only decoration: five equal horizontal stripes in the order above.
Text is always ink on paper or paper on ink. Rainbow colours are never used for body text,
because several of them are too light to read on paper.

## Technical decisions

### The camera is configured once

The CardputerZero has 512 MB of RAM, and only 64 MB is reserved for camera and graphics buffers
(`cma-64` in `config.txt`). With the launcher and desktop running, very little of it is free.

Some camera apps switch the sensor into a different mode for every photo and ask for large new
buffers each time. When that request fails, they can hang until the system kills them.
GameBot Camera avoids this by design:

- It sets up the viewfinder and the photo stream **once**, at start-up.
- If the memory is not available, it shows a clear error. It does not retry blindly.
- Photos are **1640×1232 (2 MP)**: the sensor's binned full-field mode. That needs a fraction of the
  memory of 8 MP, and it suits the gbcam spirit.

### The camera session enforces the rules

All camera access goes through a small session object that sits between the app and the camera
driver:

- it configures the camera **once**; a second start is refused instead of reconfiguring;
- every failure is reported with its reason, and the camera is released straight away;
- a photo request waits **at most a fixed time**. A camera that never answers fails the session
  instead of freezing the app;
- a photo that arrives after its deadline is dropped safely;
- the camera is released exactly once, however the app exits.

These rules are tested on a PC with a scripted fake camera, under AddressSanitizer and
ThreadSanitizer. The libcamera driver is checked against the same contract on the CardputerZero
itself.

That device testing found one thing no documentation had mentioned. After the camera starts,
libcamera hands back a few **startup frames**, taken while exposure and white balance are still
settling. They are marked as such and are not photos yet. The driver simply asks again until a
settled frame arrives, and the session's deadline still limits the wait.

### The screen never waits for the camera

Viewfinder frames arrive on the camera's thread. Each one is copied into a one-frame mailbox
(`LatestFrame`); the screen picks up the newest one about 30 times a second. A photo is taken on a
worker thread, and the screen checks for its result on the same timer, so the interface keeps
responding while a photo is taken and saved. Closing the app waits for a photo in progress before
the camera is released.

The camera is asked for a 144 × 108 viewfinder in YUYV, the format the CardputerZero's image
processor delivers (it has no RGB565 output), and GameBot Camera converts it to RGB565 for the
screen. The sensor is mounted upside down, so the camera is configured with a 180° rotation,
done by the sensor itself at no cost. If the camera cannot meet any of this, it says so instead
of showing a wrong image.

If the camera delivers a viewfinder size other than the one asked for,
the frame is cropped around its centre and scaled to fit, so the viewfinder never silently stays
on the simulated scene.

### The viewfinder uses a precomputed table

The screen shows 16-bit RGB565 colours, so there are only 65,536 colours it can display. When a look
is chosen, GameBot Camera computes the result for every one of them once (a 128 KB table). After that,
each viewfinder pixel costs a single table read. The tests check all 65,536 entries against the
full-quality path, so the preview shows the same colours the photo will have, at 16-bit precision.

### Logic without hardware is plain C++

Anything that can be computed without a screen or a camera lives in small plain-C++ libraries
(starting with `src/looks/`). They have no LVGL and no global state, and they report errors as
values. That makes them fast to test and safe to run under AddressSanitizer and UBSan.

### Every key rule in one place

What a key does depends on the page, on whether a delete is waiting, on full screen, on the help
and on how long ESC is held. All of it is decided in `AppViewModel::key` and the two page view
models, which the tests drive key by key. The screen only shows what they say, and the keyboard
code only reports which key went down or up and when.

### A notice is an event

LVGL only tells observers about a string that changed. A notice such as "No screenshot" can
happen twice in a row, and must show twice, so the app announces every notice even when its text
is the same.

### One set of rules for all the code

The project started from the M5Stack template, and its code has since been rewritten into the
same layers and style as the rest. Every target is compiled with warnings as errors, sanitizers in
Debug builds and clang-tidy, and every line belongs to someone who tests it.
