#pragma once

#include "CColor.h"
namespace rigkit {
namespace color {

/**
 * @brief Sync CMYK from RGB using a simple device-independent bridge.
 * @details Preview / fallback bridge when ICC profiles are absent. Prefer
 * `ColorIcc` (`rgbToCmykIcc`) at PDF/X emit. Formulas are the common SVG/print
 * preview bridge (uncoated-ish): K = 1 - max(R,G,B); C/M/Y from remaining.
 * Round-trip is lossy by design for K>0.
 */
void syncFromRgb(ecs::CColor& c);

/** @brief Sync RGB from CMYK using the simple preview bridge. */
void syncFromCmyk(ecs::CColor& c);

/** @brief Apply the authoring `model` lane into the other lane. */
void syncBoth(ecs::CColor& c);

/** @brief sRGB 0-1 to CMYK 0-1 (K in .w). */
glm::vec4 rgbToCmyk(const glm::vec3& rgb);

/** @brief CMYK 0-1 (K in .w) to sRGB 0-1. */
glm::vec3 cmykToRgb(const glm::vec4& cmyk);

/** @brief sRGB 0-1 to HSV: hue in degrees 0-360, saturation and value 0-1. */
glm::vec3 rgbToHsv(const glm::vec3& rgb);

/** @brief HSV (hue in degrees, saturation and value 0-1) to sRGB 0-1. */
glm::vec3 hsvToRgb(const glm::vec3& hsv);

} // namespace color
} // namespace rigkit
