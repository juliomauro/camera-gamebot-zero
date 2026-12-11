# Application Store publish record

Keep this file up to date when package metadata, listing copy, assets or submission status
change. Portal: <https://dev.cardputer.cc/#/upload>, or `czdev publish` from
[CardputerZero AppBuilder](https://github.com/CardputerZero/AppBuilder). Either channel opens a
pull request against <https://github.com/CardputerZero/packages>.

## Identity

| Where | Field | Value |
| --- | --- | --- |
| `app-builder.json` | `app_name` | `GameBot Camera` |
| `app-builder.json` | `package_name` | `gbcam` |
| `app-builder.json` | `store.author.github` | `juliomauro` |
| `app-builder.json` | `store.author.display_name` | `Julio Mauro` |
| `app-builder.json` | `store.source_repo` | <https://github.com/juliomauro/camera-gamebot-zero> |
| `app-builder.json` | `store.share_code` | `GBCA` |
| `.deb` control | Maintainer | `Julio Mauro <25463339+juliomauro@users.noreply.github.com>` |

GameBot Camera is built on StealthGuy's MIT-licensed Keychain Camera; the attribution is kept in
`LICENSE` and `README.md`.

## Package

- Debian package: `dist/GameBotCamera_0.1.0_rev1_arm64.deb`
- Package: `gbcam`
- Version: `0.1.0-rev1`
- Architecture: `arm64`
- Executable: `/usr/bin/gbcam`
- APPLaunch entry: `/usr/share/APPLaunch/applications/gbcam.desktop`
- Launcher name: `GameBot Camera`; icon `/usr/share/APPLaunch/share/images/gbcam.png`
- Installed assets under `/usr/share/gbcam/` (fonts, shutter sound). Settings `/etc/gbcam.conf`.

All shared-dir files start with the package name `gbcam`, as the store validator requires.

## Listing (from `app-builder.json`)

- Name: GameBot Camera
- Summary: Game Boy Camera for CardputerZero: dithered photos in 7 retro palettes
- Categories: Media
- Share code: `GBCA` (confirm it is free in the store registry when submitting)
- Licence: MIT
- Permissions: camera only

## Assets

- Store icon (256 × 256): `assets/images/gbcam_256.png`
- Launcher icons in the `.deb`: `gbcam.png`, `gbcam_80.png`, `gbcam_100.png`, `gbcam_128.png`, `gbcam_256.png`
- Screenshots (320 × 170): `docs/assets/screenshots/gbcam-{viewfinder-dmg,viewfinder-color,gallery,gallery-full}.png`

## Preflight

- [x] `.deb` builds; contains only the app, its icons, font, shutter sound and licences (no unused `.cube` looks)
- [x] Control fields: Package `gbcam`, Version, Architecture `arm64`, Maintainer (your GitHub no-reply, not the template default)
- [x] APPLaunch `.desktop`, executable and PNG icons are inside the package; all shared-dir files start with `gbcam`
- [x] Four clean 320 × 170 screenshots of the new UI, taken on the device
- [x] No credentials, tokens or private server details in the repository
- [x] Installed on a CardputerZero: live dithered viewfinder, crop guide, seven palettes, photo saved to `~/Pictures/GBCam`, gallery and full screen, caption on/off
- [ ] Open GameBot Camera once from the launcher, try the keys by hand and listen to the shutter
- [ ] Repository pushed to <https://github.com/juliomauro/camera-gamebot-zero> and CI green
- [ ] Record a short video of the app on a real CardputerZero for the first-release pull request
- [ ] GitHub OAuth login to the portal / `czdev` and submit (only you can do this)

## Submission result

- Status: **not yet submitted** — metadata and package prepared; awaiting the on-device video and
  your portal login.
- First release is not auto-merged: a maintainer merges it by hand after watching a short video of
  the app running on a real CardputerZero, posted in the pull request. Later versions merge
  automatically once validation passes.
