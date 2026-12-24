#pragma once

#include <glm/glm.hpp>
#include <array>

namespace rigkit {
namespace color {

/**
 * @brief One separation channel: an ink and how much of it a sample wants.
 * @details Plain 16-byte POD with no name or handle, because separators build
 * these per pixel or per halftone cell - copying must stay free of allocation.
 * Named Separation inks live on `ecs::CColor::ink` (and swatch books via
 * `ecs::CSwatchLibrary`).
 */
struct Ink {
	glm::vec3 rgb{0.f, 0.f, 0.f}; ///< Ink preview colour, sRGB 0-1
	float coverage = 0.f;		  ///< Ink amount for this sample, 0-1
};

/**
 * @brief Preview colours for the four process inks on white paper.
 * @details Standard process ink appearance, not spot measurements - good enough
 * for a separated proof on screen.
 */
inline const glm::vec3 kProcessCyan{0.f, 174.f / 255.f, 239.f / 255.f};
inline const glm::vec3 kProcessMagenta{236.f / 255.f, 0.f, 140.f / 255.f};
inline const glm::vec3 kProcessYellow{1.f, 242.f / 255.f, 0.f};
inline const glm::vec3 kProcessKey{35.f / 255.f, 31.f / 255.f, 32.f / 255.f};

/**
 * @brief Split a colour into cyan, magenta, yellow and key coverage.
 * @param rgb Source colour, channels 0-1.
 * @param strength Ink gain; floored at 0.1 so a cell never separates to nothing.
 * @return The four process inks in print order, each with coverage 0-1.
 * @details Undercolour removal matches rgbToCmyk (K = min ink), then every
 * channel scales by `strength`. Coverage is deliberately left unnormalised:
 * halftone bars and rings read amount per ink, and forcing the four to sum to
 * one crushes mid-tones into slivers.
 */
std::array<Ink, 4> separateCmyk(const glm::vec3& rgb, float strength = 1.f);

/**
 * @brief The same four inks for a CMYK quad you already have.
 * @param cmyk C, M, Y, K in 0-1 (K in `.w`), for example from a `ColorConverter` so the
 * readout follows the document profiles, or a CMYK-authored `CColor`.
 * @details `separateCmyk` is this over the simple RGB bridge.
 */
std::array<Ink, 4> separateInks(const glm::vec4& cmyk, float strength = 1.f);

} // namespace color
} // namespace rigkit
