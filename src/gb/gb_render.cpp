// SPDX-License-Identifier: MIT

#include "gb_render.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>

#include "gb_font.h"

namespace gb {
namespace {

// 4-tone palettes (darkest -> lightest), matching gbcam.py.
struct Pal {
  std::array<std::array<std::uint8_t, 3>, 4> c;
};
const std::map<std::string, Pal>& palettes() {
  static const std::map<std::string, Pal> P = {
      {"dmg", {{{{15, 56, 15}, {48, 98, 48}, {139, 172, 15}, {155, 188, 15}}}}},
      {"bgb", {{{{8, 24, 32}, {52, 104, 86}, {136, 192, 112}, {224, 248, 208}}}}},
      {"pocket", {{{{43, 50, 37}, {91, 99, 80}, {142, 149, 122}, {196, 204, 168}}}}},
      {"gray", {{{{8, 8, 8}, {96, 96, 96}, {168, 168, 168}, {236, 236, 236}}}}},
      {"amber", {{{{40, 28, 8}, {112, 80, 28}, {180, 138, 56}, {236, 206, 128}}}}},
      {"ice", {{{{12, 24, 48}, {48, 92, 140}, {120, 168, 210}, {214, 238, 255}}}}},
  };
  return P;
}

// Bayer 4x4 threshold matrix, normalized to (value + 0.5) / 16.
constexpr std::array<std::array<float, 4>, 4> BAYER = {{{0, 8, 2, 10}, {12, 4, 14, 6},
                                                       {3, 11, 1, 9}, {15, 7, 13, 5}}};
float bayer(int x, int y) { return (BAYER[y & 3][x & 3] + 0.5F) / 16.0F; }

std::uint8_t clamp8(float v) {
  if (v <= 0.0F) return 0;
  if (v >= 255.0F) return 255;
  return static_cast<std::uint8_t>(std::lround(v));
}

std::uint16_t pack565(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
  return static_cast<std::uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

// (dark, light) tones used for the frame border and text.
void pal_tones(const std::string& pal, std::array<std::uint8_t, 3>& dark,
               std::array<std::uint8_t, 3>& light) {
  if (pal == "color") {
    dark  = {24, 24, 24};
    light = {235, 235, 235};
    return;
  }
  const Pal& p = palettes().at(pal);
  dark         = p.c[0];
  light        = p.c[3];
}

// Centre-crop a source image to the 8:7 (GBW:GBH) aspect, then area-average down to w x h.
// `channels` is 1 (luma) or 3 (rgb). Returns values in [0,1].
std::vector<float> crop_and_downscale(const std::uint8_t* src, int sw, int sh, int w, int h,
                                      int channels) {
  // Largest centred crop with GBW:GBH aspect.
  long cw = sw;
  long ch = static_cast<long>(sw) * GBH / GBW;
  if (static_cast<long>(sw) * GBH > static_cast<long>(sh) * GBW) {
    cw = static_cast<long>(sh) * GBW / GBH;
    ch = sh;
  }
  const long x0 = (sw - cw) / 2;
  const long y0 = (sh - ch) / 2;

  std::vector<float> out(static_cast<std::size_t>(w) * h * channels, 0.0F);
  for (int dy = 0; dy < h; ++dy) {
    const long sy0 = y0 + static_cast<long>(dy) * ch / h;
    const long sy1 = std::max(sy0 + 1, y0 + static_cast<long>(dy + 1) * ch / h);
    for (int dx = 0; dx < w; ++dx) {
      const long sx0 = x0 + static_cast<long>(dx) * cw / w;
      const long sx1 = std::max(sx0 + 1, x0 + static_cast<long>(dx + 1) * cw / w);
      float acc[3] = {0, 0, 0};
      long n       = 0;
      for (long yy = sy0; yy < sy1; ++yy) {
        const std::uint8_t* row = src + (static_cast<std::size_t>(yy) * sw + sx0) * 3;
        for (long xx = sx0; xx < sx1; ++xx) {
          const float r = row[0], g = row[1], b = row[2];
          if (channels == 1) {
            // ITU-R 601-2 luma, as PIL "L".
            acc[0] += (r * 299.0F + g * 587.0F + b * 114.0F) / 1000.0F;
          } else {
            acc[0] += r;
            acc[1] += g;
            acc[2] += b;
          }
          row += 3;
          ++n;
        }
      }
      const float inv       = n > 0 ? 1.0F / static_cast<float>(n) : 0.0F;
      float* o              = &out[(static_cast<std::size_t>(dy) * w + dx) * channels];
      for (int c = 0; c < channels; ++c) o[c] = acc[c] * inv / 255.0F;
    }
  }
  return out;
}

// Per-channel autocontrast with a `cutoff` percent clipped from each end (like PIL cutoff=2).
void autocontrast(std::vector<float>& img, int w, int h, int channels, int cutoff_pct) {
  const std::size_t pixels = static_cast<std::size_t>(w) * h;
  for (int c = 0; c < channels; ++c) {
    std::array<long, 256> hist{};
    for (std::size_t i = 0; i < pixels; ++i) {
      hist[clamp8(img[i * channels + c] * 255.0F)]++;
    }
    const long cut = static_cast<long>(pixels) * cutoff_pct / 100;
    int lo = 0, hi = 255;
    long acc = 0;
    for (; lo < 256; ++lo) {
      acc += hist[lo];
      if (acc > cut) break;
    }
    acc = 0;
    for (; hi > 0; --hi) {
      acc += hist[hi];
      if (acc > cut) break;
    }
    if (hi <= lo) continue;  // flat channel: leave unchanged
    const float scale = 255.0F / static_cast<float>(hi - lo);
    const float flo   = static_cast<float>(lo) / 255.0F;
    for (std::size_t i = 0; i < pixels; ++i) {
      float& v = img[i * channels + c];
      v        = std::clamp((v - flo) * scale * (1.0F / 255.0F) * 255.0F, 0.0F, 1.0F);
    }
  }
}

// Simple unsharp mask: out = in + amount*(in - blur3x3), applied where |in-blur|>threshold/255.
void unsharp(std::vector<float>& img, int w, int h, int channels, float amount, float threshold) {
  if (amount <= 0.0F) return;
  std::vector<float> blur(img.size());
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      for (int c = 0; c < channels; ++c) {
        float acc = 0;
        int n     = 0;
        for (int dy = -1; dy <= 1; ++dy) {
          for (int dx = -1; dx <= 1; ++dx) {
            const int xx = std::clamp(x + dx, 0, w - 1);
            const int yy = std::clamp(y + dy, 0, h - 1);
            acc += img[(static_cast<std::size_t>(yy) * w + xx) * channels + c];
            ++n;
          }
        }
        blur[(static_cast<std::size_t>(y) * w + x) * channels + c] = acc / static_cast<float>(n);
      }
    }
  }
  const float thr = threshold / 255.0F;
  for (std::size_t i = 0; i < img.size(); ++i) {
    const float diff = img[i] - blur[i];
    if (std::fabs(diff) >= thr) img[i] = std::clamp(img[i] + amount * diff, 0.0F, 1.0F);
  }
}

void put(Image& im, int x, int y, const std::array<std::uint8_t, 3>& col) {
  if (x < 0 || y < 0 || x >= im.width || y >= im.height) return;
  std::uint8_t* p = &im.rgb[(static_cast<std::size_t>(y) * im.width + x) * 3];
  p[0]            = col[0];
  p[1]            = col[1];
  p[2]            = col[2];
}

// Draws text with the embedded 8x8 pixel font at (x,y), fixed pitch, in `col`.
void draw_text(Image& im, int x, int y, const std::string& s,
               const std::array<std::uint8_t, 3>& col, int pitch = 8) {
  int cx = x;
  for (char ch : s) {
    const int code = static_cast<unsigned char>(ch);
    if (code >= FONT_FIRST && code <= FONT_LAST) {
      const unsigned char* g = FONT8[code - FONT_FIRST];
      for (int gy = 0; gy < FONT_H; ++gy) {
        for (int gx = 0; gx < FONT_W; ++gx) {
          if (g[gy] & (1U << (7 - gx))) put(im, cx + gx, y + gy, col);
        }
      }
    }
    cx += pitch;
  }
}

int text_width(const std::string& s, int pitch = 8) {
  return static_cast<int>(s.size()) * pitch;
}

}  // namespace

const std::vector<std::string>& palette_order() {
  static const std::vector<std::string> O = {"dmg",  "bgb", "pocket", "gray",
                                             "amber", "ice", "color"};
  return O;
}

bool is_palette(const std::string& id) {
  const auto& o = palette_order();
  return std::find(o.begin(), o.end(), id) != o.end();
}

Image render(const std::uint8_t* src, int sw, int sh, const std::string& pal, float edge,
             float contrast, float brightness, float gamma) {
  Image out{GBW, GBH, std::vector<std::uint8_t>(static_cast<std::size_t>(GBW) * GBH * 3)};
  if (src == nullptr || sw <= 0 || sh <= 0) return out;

  const bool color = (pal == "color");
  const int ch     = color ? 3 : 1;
  std::vector<float> img = crop_and_downscale(src, sw, sh, GBW, GBH, ch);
  autocontrast(img, GBW, GBH, ch, 2);
  unsharp(img, GBW, GBH, ch, edge, 2.0F);

  if (color) {
    const int N      = 6;  // levels per channel -> retro "Game Boy Color" feel
    const float maxf = static_cast<float>(N - 1);
    for (int y = 0; y < GBH; ++y) {
      for (int x = 0; x < GBW; ++x) {
        std::uint8_t* o = &out.rgb[(static_cast<std::size_t>(y) * GBW + x) * 3];
        const float t   = bayer(x, y);
        for (int c = 0; c < 3; ++c) {
          const float val = img[(static_cast<std::size_t>(y) * GBW + x) * 3 + c] * maxf;
          const float low = std::floor(val);
          int level       = static_cast<int>(low) + ((val - low) > t ? 1 : 0);
          level           = std::clamp(level, 0, N - 1);
          o[c] = static_cast<std::uint8_t>(std::lround(static_cast<float>(level) * 255.0F / maxf));
        }
      }
    }
    return out;
  }

  // Mono: contrast/brightness, gamma, then 4-level Bayer dither into the palette.
  const Pal& p = palettes().at(pal);
  for (int y = 0; y < GBH; ++y) {
    for (int x = 0; x < GBW; ++x) {
      float g = img[static_cast<std::size_t>(y) * GBW + x];
      g       = std::clamp((g - 0.5F) * contrast + 0.5F * brightness, 0.0F, 1.0F);
      if (gamma != 1.0F) g = std::pow(g, gamma);
      const float val = g * 3.0F;  // L=4
      const float low = std::floor(val);
      int level       = static_cast<int>(low) + ((val - low) > bayer(x, y) ? 1 : 0);
      level           = std::clamp(level, 0, 3);
      std::uint8_t* o = &out.rgb[(static_cast<std::size_t>(y) * GBW + x) * 3];
      o[0]            = p.c[level][0];
      o[1]            = p.c[level][1];
      o[2]            = p.c[level][2];
    }
  }
  return out;
}

void render_preview(const std::uint8_t* src565, int sw, int sh, int ow, int oh,
                    const std::string& pal, std::uint16_t* out, float contrast, float brightness,
                    float gamma) {
  if (out == nullptr || ow <= 0 || oh <= 0) return;
  if (src565 == nullptr || sw <= 0 || sh <= 0) {
    std::fill(out, out + static_cast<std::size_t>(ow) * oh, std::uint16_t{0});
    return;
  }
  const auto* src  = reinterpret_cast<const std::uint16_t*>(src565);
  const bool color = (pal == "color");
  const int ch     = color ? 3 : 1;

  // Chunky grid at the output aspect (~128 wide, like the saved photo).
  const int gw = GBW;
  const int gh = std::max(
      1, static_cast<int>(std::lround(static_cast<float>(GBW) * static_cast<float>(oh) /
                                      static_cast<float>(ow))));

  // Centre-crop the source to the output aspect so the look fills the screen.
  long cw = sw;
  long cht = static_cast<long>(sw) * oh / ow;
  if (static_cast<long>(sw) * oh >= static_cast<long>(sh) * ow) {
    cw  = static_cast<long>(sh) * ow / oh;  // source wider than target: crop width
    cht = sh;
  }
  cw            = std::clamp<long>(cw, 1, sw);
  cht           = std::clamp<long>(cht, 1, sh);
  const long x0 = (sw - cw) / 2;
  const long y0 = (sh - cht) / 2;

  // Area-average down to the grid, unpacking RGB565 to [0,1] values.
  std::vector<float> img(static_cast<std::size_t>(gw) * gh * ch, 0.0F);
  for (int dy = 0; dy < gh; ++dy) {
    const long sy0 = y0 + static_cast<long>(dy) * cht / gh;
    const long sy1 = std::max(sy0 + 1, y0 + static_cast<long>(dy + 1) * cht / gh);
    for (int dx = 0; dx < gw; ++dx) {
      const long sx0 = x0 + static_cast<long>(dx) * cw / gw;
      const long sx1 = std::max(sx0 + 1, x0 + static_cast<long>(dx + 1) * cw / gw);
      float acc[3] = {0, 0, 0};
      long n       = 0;
      for (long yy = sy0; yy < sy1; ++yy) {
        const std::uint16_t* row = src + static_cast<std::size_t>(yy) * sw + sx0;
        for (long xx = sx0; xx < sx1; ++xx) {
          const std::uint16_t px = *row++;
          const float r          = static_cast<float>(((px >> 11) & 0x1F) * 255) / 31.0F;
          const float g          = static_cast<float>(((px >> 5) & 0x3F) * 255) / 63.0F;
          const float b          = static_cast<float>((px & 0x1F) * 255) / 31.0F;
          if (ch == 1) {
            acc[0] += (r * 299.0F + g * 587.0F + b * 114.0F) / 1000.0F;
          } else {
            acc[0] += r;
            acc[1] += g;
            acc[2] += b;
          }
          ++n;
        }
      }
      const float inv = n > 0 ? 1.0F / static_cast<float>(n) : 0.0F;
      float* o        = &img[(static_cast<std::size_t>(dy) * gw + dx) * ch];
      for (int c = 0; c < ch; ++c) o[c] = acc[c] * inv / 255.0F;
    }
  }

  // Match the saved photo's tonality so the preview is WYSIWYG (the still render autocontrasts).
  autocontrast(img, gw, gh, ch, 2);

  // Dither into the palette on the grid.
  std::vector<std::uint16_t> grid(static_cast<std::size_t>(gw) * gh);
  if (color) {
    const int N      = 6;
    const float maxf = static_cast<float>(N - 1);
    for (int y = 0; y < gh; ++y) {
      for (int x = 0; x < gw; ++x) {
        const float t = bayer(x, y);
        std::uint8_t c3[3];
        for (int c = 0; c < 3; ++c) {
          const float val = img[(static_cast<std::size_t>(y) * gw + x) * 3 + c] * maxf;
          const float low = std::floor(val);
          int level       = static_cast<int>(low) + ((val - low) > t ? 1 : 0);
          level           = std::clamp(level, 0, N - 1);
          c3[c] = static_cast<std::uint8_t>(std::lround(static_cast<float>(level) * 255.0F / maxf));
        }
        grid[static_cast<std::size_t>(y) * gw + x] = pack565(c3[0], c3[1], c3[2]);
      }
    }
  } else {
    const Pal& p = palettes().at(pal);
    for (int y = 0; y < gh; ++y) {
      for (int x = 0; x < gw; ++x) {
        float g = img[static_cast<std::size_t>(y) * gw + x];
        g       = std::clamp((g - 0.5F) * contrast + 0.5F * brightness, 0.0F, 1.0F);
        if (gamma != 1.0F) g = std::pow(g, gamma);
        const float val = g * 3.0F;
        const float low = std::floor(val);
        int level       = static_cast<int>(low) + ((val - low) > bayer(x, y) ? 1 : 0);
        level           = std::clamp(level, 0, 3);
        grid[static_cast<std::size_t>(y) * gw + x] = pack565(p.c[level][0], p.c[level][1], p.c[level][2]);
      }
    }
  }

  // NEAREST-upscale the grid to fill the output (chunky Game Boy pixels).
  for (int y = 0; y < oh; ++y) {
    const int gy              = std::min(gh - 1, y * gh / oh);
    const std::uint16_t* grow = &grid[static_cast<std::size_t>(gy) * gw];
    std::uint16_t* orow       = out + static_cast<std::size_t>(y) * ow;
    for (int x = 0; x < ow; ++x) orow[x] = grow[std::min(gw - 1, x * gw / ow)];
  }
}

Image frame(const Image& gb, const std::string& pal, const std::string& top,
            const std::string& bottom, int scale) {
  constexpr int pad_x = 11, top_band = 20, bottom_band = 22;
  const int W = GBW + pad_x * 2;            // 150
  const int H = GBH + top_band + bottom_band;  // 154
  std::array<std::uint8_t, 3> dark{}, light{};
  pal_tones(pal, dark, light);

  Image c{W, H, std::vector<std::uint8_t>(static_cast<std::size_t>(W) * H * 3)};
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x) put(c, x, y, dark);

  // Double border.
  auto rect = [&](int x0, int y0, int x1, int y1) {
    for (int x = x0; x <= x1; ++x) {
      put(c, x, y0, light);
      put(c, x, y1, light);
    }
    for (int y = y0; y <= y1; ++y) {
      put(c, x0, y, light);
      put(c, x1, y, light);
    }
  };
  rect(1, 1, W - 2, H - 2);
  rect(3, 3, W - 4, H - 4);

  // Paste the rendered photo.
  for (int y = 0; y < gb.height; ++y)
    for (int x = 0; x < gb.width; ++x) {
      const std::uint8_t* s = &gb.rgb[(static_cast<std::size_t>(y) * gb.width + x) * 3];
      put(c, pad_x + x, top_band + y, {s[0], s[1], s[2]});
    }

  // Top wordmark, centred in the safe band [5 .. top_band].
  const int tw = text_width(top);
  const int ty = 5 + std::max(0, (top_band - 5 - FONT_H) / 2);
  draw_text(c, (W - tw) / 2, ty, top, light);

  // Bottom wordmark, centred in the safe band [GBH+top .. H-5]. Skipped when `bottom` is empty.
  if (!bottom.empty()) {
    const int bw = text_width(bottom);
    const int by = GBH + top_band + std::max(0, (bottom_band - 5 - FONT_H) / 2);
    const int bx = (W - bw) / 2;
    draw_text(c, bx, by, bottom, light);
  }

  // NEAREST upscale.
  const int s = std::max(1, scale);
  Image up{W * s, H * s, std::vector<std::uint8_t>(static_cast<std::size_t>(W) * s * H * s * 3)};
  for (int y = 0; y < up.height; ++y) {
    const int sy = y / s;
    for (int x = 0; x < up.width; ++x) {
      const std::uint8_t* src = &c.rgb[(static_cast<std::size_t>(sy) * W + x / s) * 3];
      std::uint8_t* dst       = &up.rgb[(static_cast<std::size_t>(y) * up.width + x) * 3];
      dst[0] = src[0];
      dst[1] = src[1];
      dst[2] = src[2];
    }
  }
  return up;
}

}  // namespace gb
