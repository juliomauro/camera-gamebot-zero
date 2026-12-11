// SPDX-License-Identifier: MIT
//
// Maps a colour through a 3D LUT with trilinear interpolation.

#pragma once

#include "looks/cube_lut.h"

namespace kcam::looks {

// Returns the colour that `lut` assigns to `input`.
// - Input channels are clamped to [0, 1]; NaN counts as 0.
// - Between grid points the result is interpolated trilinearly, so grid points are reproduced
//   exactly and any affine colour transform is reproduced everywhere.
// - Output channels are clamped to [0, 1].
// Precondition: `lut` comes from parse_cube() (size >= 2, size^3 table entries).
Rgb apply_lut(const CubeLut& lut, Rgb input);

}  // namespace kcam::looks
