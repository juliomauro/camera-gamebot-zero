# Using GameBot Camera

![GameBot Camera viewfinder in the DMG palette](assets/screenshots/gbcam-viewfinder-dmg.png)

The whole screen is a live viewfinder, already rendered in the Game Boy look of the current
palette, so the preview matches the photo you get. A bright crop guide marks the 8:7 region that
becomes the picture; everything outside it is darkened. A thin bar at the top shows the palette
name, whether the caption is on, and the palette position (for example `1/7`); a bar at the
bottom shows the five keys as icons. Everything works from the keyboard.

| Key | Camera | Gallery |
| --- | --- | --- |
| `4` | Open the gallery | Back to the camera |
| `5` | Previous palette | Newer photo |
| `6` | Take a photo | Full screen |
| `7` | Next palette | Older photo |
| `8` | Caption on / off | Delete the photo: `8` again confirms |
| `R` | Record a video: `R` again stops | &mdash; |
| `ESC` | Hold to exit | Back to the camera, or cancel a delete |
| `Fn` + `H` | Keyboard help | Keyboard help |
| `Fn` + `J` | Screenshot | Screenshot |

There are seven palettes: **DMG** (classic Game Boy green), **Green**, **Pocket**, **Gray**,
**Amber**, **Ice**, and **Color** (the real colours, posterized and dithered). GameBot Camera
remembers the palette you used last and starts on it next time.

The top bar also shows the caption state: `NAME` prints `M5STACK` / `Cardputer Zero` on the photo
frame, `NO NAME` leaves a plain border. Press `8` to switch.

The status line at the bottom only appears when there is something to say:

| You see | It means |
| --- | --- |
| `Saved` | The photo is in `~/Pictures/GBCam` |
| `Not saved` | The photo could not be written (for example, the card is full) |
| `Camera error` | The camera did not deliver a photo in time |
| `no signal` | There is no camera yet, as in the desktop simulator |

## Gallery

![GameBot Camera gallery](assets/screenshots/gbcam-gallery.png)

Press `4` to see your photos, newest first, each shown with its print frame on the Game Boy
screen. The number at the top shows where you are, for example `2/12`; `No photos` means none have
been taken yet. Press `4` or `ESC` to go back and shoot.

Press `6` to see the whole photo on the full screen; `5` and `7` still move between photos, and
any other key or `ESC` brings the gallery back.

To delete a photo, press `8` twice: the first press arms it, the second deletes it; any other key
or `ESC` keeps it. The gallery then shows the next older photo.

## Photos

Each shot plays a short shutter sound.

Photos are JPEGs with the Game Boy render and the print frame already applied, named after the
time they were taken, for example `GB_20261128_150239.jpg`, in `~/Pictures/GBCam`. Copy them to a
computer with `scp`, a USB cable or the Files app.

In the desktop simulator there is no camera: the viewfinder shows a generated scene marked
**SIMULATION**, so you can still try the palettes.

## Videos

Press `R` to start recording and `R` again to stop. While a video is recording a red dot shows at
the top left of the viewfinder and the status line counts the time as `REC 0:07`; the palette,
shutter and caption keys are held until you stop, so the look stays the same for the whole clip. A
recording stops on its own after 30 seconds.

Every frame goes through the same Game Boy render as the preview, so a video looks just like the
photos, in the palette you were on when you started. There is no sound.

A video is saved as an MP4 (H.264) alongside a poster still, both named after the time you started,
for example `GB_20261128_150239.mp4` and `GB_20261128_150239.jpg`, in `~/Pictures/GBCam`. In the
gallery the poster carries a small **VIDEO** tag; deleting it removes the MP4 with it. To watch a
video, copy the `.mp4` to a computer or phone with `scp`, a USB cable or the Files app, as the
gallery plays only the poster.

## Light and dark

The theme follows `dark_mode` (`yes` or `no`) in the `[application]` section of
`~/.config/gbcam/gbcam.conf`, or of `/etc/gbcam.conf` when you have no file of your
own. In the simulator it is `config/gbcam.conf` in the repository.
