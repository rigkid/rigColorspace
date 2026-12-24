#pragma once

#include "CColor.h"
#include "ColorIcc.h"

#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <memory>
#include <string>

namespace rigkit {
namespace color {

/**
 * @brief Profile-aware RGB / CMYK converter for interactive editing.
 * @details Build one per (RGB profile, CMYK profile, intent) and reuse it: the Little CMS
 * transforms are opened once, so a picker can convert on every drag step. Copies are cheap
 * and share the same transforms. A default-constructed converter, or one whose profiles
 * cannot be opened, uses the simple `rgbToCmyk` / `cmykToRgb` bridge in both directions, so
 * the two lanes never disagree about which model is in use. Check `usesIcc()` to tell.
 *
 * Does not read the document, pick profiles for you, or tag colours with a profile. The
 * caller resolves the paths (`ColorProfiles.h`) and decides when to rebuild.
 */
class ColorConverter {
  public:
	/** @brief Simple bridge, no profiles. */
	ColorConverter() = default;

	/**
	 * @brief Open RGB to CMYK and CMYK to RGB transforms between two profiles.
	 * @param rgbIccPath Working RGB profile (the colour the preview and `rgba` are in).
	 * @param cmykIccPath Destination CMYK profile (the press condition).
	 * @param intent Rendering intent for both directions.
	 * @details Empty or unreadable paths leave the converter on the simple bridge.
	 */
	ColorConverter(const std::string& rgbIccPath, const std::string& cmykIccPath,
				   RenderingIntent intent = RenderingIntent::RelativeColorimetric);

	/** @brief True when both transforms opened; false means the simple bridge. */
	bool usesIcc() const { return static_cast<bool>(m_impl); }

	/** @brief sRGB-like working RGB 0-1 to CMYK 0-1 (K in .w). */
	glm::vec4 toCmyk(const glm::vec3& rgb) const;

	/** @brief CMYK 0-1 (K in .w) to working RGB 0-1. */
	glm::vec3 toRgb(const glm::vec4& cmyk) const;

	/** @brief Fill `cmyk` from `rgba`. Alpha is untouched. */
	void syncFromRgb(ecs::CColor& c) const;

	/** @brief Fill `rgba` from `cmyk`. Alpha is untouched. */
	void syncFromCmyk(ecs::CColor& c) const;

	/** @brief Apply the authoring `model` lane into the other lane. */
	void syncBoth(ecs::CColor& c) const;

  private:
	struct Impl;
	std::shared_ptr<const Impl> m_impl;
};

} // namespace color
} // namespace rigkit
