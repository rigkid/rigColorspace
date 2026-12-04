#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "ColorIcc.h"

namespace rigkit {
namespace color {

/** @brief Edge length of a cubic colour LUT (GLES2-friendly 2D atlas). */
constexpr int kColourLutSize = 17;

/**
 * @brief Bake a soft-proof RGB LUT as a 2D atlas (width = N*N, height = N).
 * @details Each voxel (r,g,b) maps through Dest CMYK and back to display RGB.
 * Atlas layout: slice `b` is an NxN tile at x = b*N; sample with bilinear + Z lerp.
 * @return false when ICC transform cannot be built (out untouched).
 */
bool bakeSoftProofLutRgb8(std::vector<std::uint8_t>& rgbaOut, int& atlasW, int& atlasH,
						  const std::string& srcIccPath, const std::string& destIccPath,
						  const std::string& displayIccPath = {},
						  RenderingIntent intent = RenderingIntent::RelativeColorimetric,
						  int n = kColourLutSize);

/**
 * @brief Bake a Dest CMYK to display RGB LUT as a 2D atlas (width = N*N, height = N*N).
 * @details Voxel (C,M,Y,K) at atlas x = Y*N+C, y = K*N+M. Default N=9 for interactive
 * preview. Export still uses full-buffer ICC.
 */
bool bakeCmykToRgbLut8(std::vector<std::uint8_t>& rgbaOut, int& atlasW, int& atlasH,
					   const std::string& cmykIccPath, const std::string& displayIccPath,
					   RenderingIntent intent = RenderingIntent::RelativeColorimetric, int n = 9);

/** @brief Stable key for cache invalidation (paths + intent + mode tag). */
std::string colourLutKey(std::string_view mode, std::string_view a, std::string_view b,
						 std::string_view c, std::string_view intent);

} // namespace color
} // namespace rigkit
