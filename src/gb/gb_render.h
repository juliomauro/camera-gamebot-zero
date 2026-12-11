// SPDX-License-Identifier: MIT
//
// Game Boy Camera look in portable C++ (no LVGL, no I/O): 128x112, ordered Bayer
// dithering, 7 palettes (incl. a posterized "color" mode) and the classic print frame.
// Ported from the calibrated Python prototype (Projects/GBCam/gbcam.py).

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace gb {

constexpr int GBW = 128;  // native Game Boy Camera resolution (8:7)
constexpr int GBH = 112;

struct Image {
  int width  = 0;
  int height = 0;
  std::vector<std::uint8_t> rgb;  // RGB888, rows packed
};

// Ordered list of palette ids (last is the special "color" mode).
const std::vector<std::string>& palette_order();
bool is_palette(const std::string& id);

// Renders a source RGB888 image (any size) to the 128x112 Game Boy look for `pal`.
Image render(const std::uint8_t* src,
             int sw,
             int sh,
             const std::string& pal,
             float edge       = 1.3F,
             float contrast   = 1.25F,
             float brightness = 0.96F,
             float gamma      = 1.25F);

// Composes the classic print frame around a 128x112 `gb` image and NEAREST-upscales by `scale`.
// `pal` only chooses the border/text tones; `gb` is already rendered.
Image frame(const Image& gb,
            const std::string& pal,
            const std::string& top,
            const std::string& bottom,
            int scale = 6);

// Live-viewfinder path: fills an ow x oh RGB565 buffer with the Game Boy look of a packed-RGB565
// source frame. Crops the source to the output aspect (so it fills the screen), renders the
// dither on a ~128-wide chunky grid and NEAREST-upscales. Skips autocontrast/unsharp so it can
// run every frame. `out` must hold ow * oh uint16.
void render_preview(const std::uint8_t* src565,
                    int sw,
                    int sh,
                    int ow,
                    int oh,
                    const std::string& pal,
                    std::uint16_t* out,
                    float contrast   = 1.25F,
                    float brightness = 0.96F,
                    float gamma      = 1.25F);

}  // namespace gb
