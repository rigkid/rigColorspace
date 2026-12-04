#pragma once

#include <glm/glm.hpp>
#include <cstdint>
#include <vector>
#include "CColor.h"

namespace rigkit {
namespace color {

/** @brief Colour-wheel relationships used to grow a palette from one colour. */
enum class Harmony : uint8_t {
	Complementary = 0,
	Triadic = 1,
	Tetradic = 2,
	Analogous = 3,
	SplitComplementary = 4,
	Monochromatic = 5
};

/** @brief Rotate hue by `degrees`; saturation, value and alpha hold. */
glm::vec4 shiftHue(const glm::vec4& rgba, float degrees);

/** @brief Scale saturation by `factor`; hue, value and alpha hold. */
glm::vec4 adjustSaturation(const glm::vec4& rgba, float factor);

/** @brief Scale value by `factor`; hue, saturation and alpha hold. */
glm::vec4 adjustBrightness(const glm::vec4& rgba, float factor);

/**
 * @brief The opposite colour on the wheel.
 * @details A near-grey input carries no usable hue, so it flips to black or
 * white by grey value rather than rotating 180 degrees to itself.
 */
glm::vec4 complementary(const glm::vec4& rgba);

/** @brief Two colours at +120 and +240 degrees. */
std::vector<glm::vec4> triadic(const glm::vec4& rgba);

/** @brief Three colours at +90, +180 and +270 degrees. */
std::vector<glm::vec4> tetradic(const glm::vec4& rgba);

/** @brief Two neighbours at -/+ `degrees`. */
std::vector<glm::vec4> analogous(const glm::vec4& rgba, float degrees = 30.f);

/** @brief Two colours either side of the complement, at +150 and +210 degrees. */
std::vector<glm::vec4> splitComplementary(const glm::vec4& rgba);

/** @brief `count` tints of one hue, stepping saturation and value together. */
std::vector<glm::vec4> monochromatic(const glm::vec4& rgba, int count = 5);

/** @brief Colours for `harmony`, not including the input colour. */
std::vector<glm::vec4> harmonyOf(const glm::vec4& rgba, Harmony harmony);

/** @brief Display name of a harmony, for menus and generated swatch names. */
const char* harmonyName(Harmony harmony);

/**
 * @brief Append the harmony of swatch `index` to the library.
 * @details New swatches are named after the source, e.g. "Cyan (Triadic 1)",
 * and carry both colour lanes. Out-of-range `index` does nothing.
 * @return How many swatches were appended.
 */
int appendHarmony(ecs::CSwatchLibrary& library, int index, Harmony harmony);

} // namespace color
} // namespace rigkit
