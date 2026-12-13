# GameBot Camera

![GameBot Camera logo](assets/logo.png){ width="120" align=right }

**A Game Boy Camera for the M5Stack CardputerZero.**
The whole screen is a live, dithered viewfinder: what you see is what you get.

GameBot Camera is inspired by the Nintendo Game Boy Camera. It does very few
things, and each of them is covered by tests:

- **Live Game Boy viewfinder** fills the screen, already dithered into the current palette.
- **A crop guide** marks the 8:7 region that becomes the photo.
- **Seven palettes**: DMG green, Green, Pocket, Gray, Amber, Ice, and a posterized Color mode.
- **The classic print frame** (`M5STACK` / `Cardputer Zero`), which you can switch off.
- **Video recording** to MP4 in the same Game Boy look, started and stopped with `R`.
- **A gallery** of your photos, newest first, full screen if you like, with a delete that asks first.

![GameBot Camera viewfinder in the DMG palette](assets/screenshots/gbcam-viewfinder-dmg.png)

## Where to go next

| I want to… | Read |
| --- | --- |
| Learn the keys | [Using GameBot Camera](usage.md) |
| Install it or try the simulator | [Install](install.md) |
| Understand the Game Boy render and the technical choices | [Design](design.md) |
| Help build it | [Contributing](contributing.md) |
