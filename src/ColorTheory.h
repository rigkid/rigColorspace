#pragma once

#include <glm/glm.hpp>

namespace rigkit {
namespace color {

/**
 * @brief Grey value and contrast helpers over sRGB colour.
 * @details Pure functions - they read floats and return floats, no components.
 * Channels are 0-1. Grey value stays a 0-100 percentage so print sheets, UI
 * readouts, and swatch tools all quote the same number.
 */

/** @brief WCAG relative luminance, 0-1. */
float relativeLuminance(const glm::vec3& rgb);

/** @brief WCAG relative luminance as a percentage, 0-100. */
float greyValuePercent(const glm::vec3& rgb);

/** @brief Perceived grey (0.299R + 0.587G + 0.114B) as a percentage, 0-100. */
float greyValueSimple(const glm::vec3& rgb);

/** @brief True when R, G and B all sit within `channelEpsilon` of each other. */
bool isNeutralGrey(const glm::vec3& rgb, float channelEpsilon = 2.f / 255.f);

/** @brief Desaturated R=G=B at the same grey value; alpha is kept. */
glm::vec4 toGreyEquivalent(const glm::vec4& rgba);

/** @brief WCAG contrast ratio, 1.0 to 21.0. */
float contrastRatio(const glm::vec3& a, const glm::vec3& b);

/** @brief Ratio passes WCAG AA for normal text (4.5:1). */
bool meetsContrastAA(float ratio);

/** @brief Ratio passes WCAG AAA for normal text (7:1). */
bool meetsContrastAAA(float ratio);

/** @brief CIE Lab under D65: L* 0-100, a* and b* roughly -128 to 127. */
glm::vec3 toLab(const glm::vec3& rgb);

/**
 * @brief Re-light a colour until it reads at `targetPercent` grey value.
 * @details Hue and saturation hold, alpha is kept. Solved by bisection on HSV
 * value, since luminance does not track value linearly under the sRGB curve.
 * A saturated hue caps at its own gamut: pure red cannot reach 80 percent, so
 * it lands as close as it can rather than washing out.
 */
glm::vec4 withGreyValuePercent(const glm::vec4& rgba, float targetPercent);

} // namespace color
} // namespace rigkit
