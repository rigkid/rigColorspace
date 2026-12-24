#pragma once

#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <cstdint>
#include <string>
#include <string_view>

namespace rigkit {
namespace color {

/**
 * @brief ICC rendering intent (kebab literals match Rig `document.renderingIntent`).
 */
enum class RenderingIntent {
	Perceptual = 0,
	RelativeColorimetric = 1,
	Saturation = 2,
	AbsoluteColorimetric = 3,
};

/** @brief Parse a kebab intent; unknown or empty uses RelativeColorimetric. */
RenderingIntent parseRenderingIntent(std::string_view literal);

/** @brief The kebab literal for an intent (inverse of `parseRenderingIntent`). */
const char* renderingIntentLiteral(RenderingIntent intent);

/**
 * @brief Convert one RGB pixel through ICC profiles to CMYK (0-1, K in .w).
 * @details Falls back to the heuristic `rgbToCmyk` when either profile path is
 * empty or lcms2 cannot open the transform. Never mutates source files.
 */
glm::vec4 rgbToCmykIcc(const glm::vec3& rgb, const std::string& srcIccPath,
					   const std::string& dstIccPath,
					   RenderingIntent intent = RenderingIntent::RelativeColorimetric);

/**
 * @brief Convert interleaved RGB8 pixels to CMYK8 via ICC.
 * @return false when the transform cannot be built (out untouched).
 */
bool convertRgb8ToCmyk8(const std::uint8_t* rgb, std::size_t pixelCount, std::uint8_t* cmykOut,
						const std::string& srcIccPath, const std::string& dstIccPath,
						RenderingIntent intent = RenderingIntent::RelativeColorimetric);

/**
 * @brief Convert interleaved CMYK8 pixels to RGB8 via ICC.
 * @return false when the transform cannot be built (out untouched).
 */
bool convertCmyk8ToRgb8(const std::uint8_t* cmyk, std::size_t pixelCount, std::uint8_t* rgbOut,
						const std::string& srcIccPath, const std::string& dstIccPath,
						RenderingIntent intent = RenderingIntent::RelativeColorimetric);

/**
 * @brief Soft-proof RGB8: src RGB to Dest CMYK to display RGB (same buffer size).
 * @details `displayIccPath` empty uses the src profile as the display target.
 */
bool softProofRgb8(const std::uint8_t* rgbIn, std::size_t pixelCount, std::uint8_t* rgbOut,
				   const std::string& srcIccPath, const std::string& destIccPath,
				   const std::string& displayIccPath = {},
				   RenderingIntent intent = RenderingIntent::RelativeColorimetric);

/** @brief True when RGB is in Dest gamut under relative colorimetric (round-trip check). */
bool isRgbInDestGamut(const glm::vec3& rgb, const std::string& srcIccPath,
					  const std::string& dstIccPath,
					  RenderingIntent intent = RenderingIntent::RelativeColorimetric,
					  float epsilon = 0.02f);

} // namespace color
} // namespace rigkit
