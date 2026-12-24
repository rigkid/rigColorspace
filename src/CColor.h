#pragma once

#include <glm/glm.hpp>
#include <cstdint>
#include <entt/entt.hpp>
#include <string>
#include <vector>
#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/** @brief How the authoring color is stored (display vs print lane). */
enum class ColorModel : uint8_t { RGB = 0, CMYK = 1 };

/**
 * @brief Tagged working / display space for RGB preview.
 * @details sRGB is the floor. DisplayP3 reserved for later ICC / wide-gamut work.
 */
enum class ColorWorkingSpace : uint8_t { sRGB = 0, DisplayP3 = 1 };

/**
 * @brief Portable color - RGB preview + CMYK print values.
 * @details Speaks `rig.paint.solid` (`rgba` + optional `cmyk` + optional `ink`).
 * `model` / `space` are host authoring lanes. Both colour lanes stay filled when
 * synced via ColorConvert. Alpha lives on `rgba.a` (0-1). CMYK channels are 0-1.
 * Non-empty `ink` is a Separation colorant name; empty = process / RGB-only.
 * `overprintFill` / `overprintStroke` map to PDF `op` / `OP`.
 * Display labels stay on `rig.meta.named`, not here.
 */
struct CColor {
	int model = static_cast<int>(ColorModel::RGB);
	int space = static_cast<int>(ColorWorkingSpace::sRGB);
	glm::vec4 rgba{0.f, 0.f, 0.f, 1.f}; ///< R,G,B,A in working space (0-1)
	glm::vec4 cmyk{0.f, 0.f, 0.f, 0.f}; ///< C,M,Y,K (0-1); K in .w
	std::string ink;					///< Separation colorant; empty = not a spot
	bool overprintFill = false;
	bool overprintStroke = false;

	/** @brief The RGB preview as a vec4: `static_cast<glm::vec4>(color)`. */
	explicit operator glm::vec4() const { return rgba; }

	/** @brief An RGB-authored colour: @p rgba preview, empty CMYK lane, no ink. */
	static CColor fromRgba(const glm::vec4& rgba) {
		CColor c;
		c.rgba = rgba;
		return c;
	}

	/** @brief Every field equal, including the CMYK lane, ink and overprint flags. */
	bool operator==(const CColor&) const = default;

	std::vector<sProp> GetProperties() {
		static constexpr const char* kModelNames[] = {"RGB", "CMYK"};
		static constexpr const char* kSpaceNames[] = {"sRGB", "DisplayP3"};
		return {{0, "Model", EPT_ENUM, &model, kModelNames, 2},
				{1, "Space", EPT_ENUM, &space, kSpaceNames, 2},
				{2, "RGBA", EPT_COLOR, &rgba},
				{3, "CMYK", EPT_VEC4, &cmyk},
				{4, "Ink", EPT_STRING, &ink},
				{5, "Overprint Fill", EPT_BOOL, &overprintFill},
				{6, "Overprint Stroke", EPT_BOOL, &overprintStroke}};
	}
};

/**
 * @brief Fill by paint entity - speaks `rig.paint.fill`.
 * @details Parent edited via hierarchy / author helpers, not the property grid.
 */
struct CPaintFill {
	static constexpr bool kNoProperties = true;
	entt::entity paint{entt::null};
};

/**
 * @brief Stroke by paint entity - speaks `rig.paint.stroke`.
 * @details `width` is content units; absent Contract default is 1.
 */
struct CPaintStroke {
	static constexpr bool kNoProperties = true;
	entt::entity paint{entt::null};
	float width = 1.f;
};

/**
 * @brief One named swatch in a document library.
 * @details Toward `rig.paint.library` membership; still index-based, not entity refs.
 * `name` is the swatch label (maps toward `rig.meta.named`); spot colorant is
 * `color.ink`.
 */
struct CSwatch {
	std::string name = "Swatch";
	CColor color{};
	int gradientIndex = -1; ///< Optional index into CPaintLibrary (-1 = solid)
};

/**
 * @brief Doc-owned swatch book (Fill/Stroke library).
 * @details Lives on the plot-doc entity alongside CPaintLibrary. Partial map of
 * `rig.paint.library` (entity paint list) - still local indices.
 */
struct CSwatchLibrary {
	std::vector<CSwatch> swatches;
	int activeFill = -1;
	int activeStroke = -1;

	bool empty() const { return swatches.empty(); }
	void clear() {
		swatches.clear();
		activeFill = -1;
		activeStroke = -1;
	}

	std::vector<sProp> GetProperties() {
		return {{0, "Active Fill", EPT_INT, &activeFill},
				{1, "Active Stroke", EPT_INT, &activeStroke}};
	}
};

/**
 * @brief How one named ink is handled on output.
 * @details `alias` prints this ink on another ink's plate (empty = none).
 * `toProcess` prints it as its CMYK equivalent instead of a Separation.
 */
struct InkRule {
	std::string ink;
	std::string alias;
	bool toProcess = false;
};

/**
 * @brief Document ink handling (Ink Manager) - host extension `x.rigkit.ink_setup`.
 * @details Applies at output and in the separation preview; swatches and paints keep
 * their spot `ink` names. `allToProcess` is the "All Spots to Process" switch.
 * One per document; resolve through `color::resolveInk` (InkSetup.h), not by hand.
 */
struct CInkSetup {
	static constexpr bool kNoProperties = true;
	std::vector<InkRule> rules;
	bool allToProcess = false;

	const InkRule* find(const std::string& ink) const {
		for (const auto& rule : rules) {
			if (rule.ink == ink) {
				return &rule;
			}
		}
		return nullptr;
	}
	bool empty() const { return rules.empty() && !allToProcess; }
};

} // namespace ecs
} // namespace rigkit
