#pragma once

#include <entt/entt.hpp>
#include <string>

#include "CColor.h"

namespace rigkit {
namespace color {

/**
 * @brief Where a paint's ink lands on output.
 * @details `spot` false means process: print the paint's CMYK values. Otherwise print on
 * the plate named `ink` (the paint's own ink, or the alias target).
 */
struct InkTarget {
	bool spot = false;
	std::string ink;
};

/**
 * @brief Apply the document's ink handling to one paint's ink name.
 * @param setup Document `CInkSetup`, or null for no overrides.
 * @param ink `CColor::ink`; empty is always process.
 * @details Order: a spot marked to-process (or "All Spots to Process") becomes process;
 * otherwise aliases are followed (cycle-safe, eight hops) and the final ink is checked
 * against the same to-process rules. Preview and PDF writer both call this, so the
 * plate the screen shows is the plate the file carries.
 */
InkTarget resolveInk(const ecs::CInkSetup* setup, const std::string& ink);

/** @brief How many places name one spot ink. */
struct InkUsage {
	int swatches = 0; ///< Swatch library entries whose colour carries the ink
	int objects = 0;  ///< Paint entities (`CColor`) carrying the ink
};

/** @brief Count the swatches and paint entities that name @p ink. */
InkUsage inkUsage(entt::registry& reg, const std::string& ink);

/**
 * @brief Rename a spot ink everywhere: swatches, paint entities, Ink Manager rules and aliases.
 * @details Renaming onto an ink that already exists merges the two. Swatches that carry the
 * old ink as their label take the new label too. Returns the number of colours changed.
 * Process names and empty names are the caller's to refuse.
 */
int renameInk(entt::registry& reg, const std::string& from, const std::string& to);

/**
 * @brief Delete a spot ink that no object uses.
 * @details Swatches that named it become process swatches (the ink is cleared, CMYK kept), and
 * rules and aliases that mention it go. Refuses (returns -1, changes nothing) while any paint
 * entity still uses the ink. Otherwise returns the number of swatches changed.
 */
int releaseInk(entt::registry& reg, const std::string& ink);

/** @brief The document's `CInkSetup`, or null when none exists. */
const ecs::CInkSetup* findInkSetup(entt::registry& reg);

/** @brief The document's `CInkSetup`, created on the first entity of the registry if absent. */
ecs::CInkSetup& ensureInkSetup(entt::registry& reg, entt::entity owner);

} // namespace color
} // namespace rigkit
