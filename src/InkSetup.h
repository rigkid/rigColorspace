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

/** @brief The document's `CInkSetup`, or null when none exists. */
const ecs::CInkSetup* findInkSetup(entt::registry& reg);

/** @brief The document's `CInkSetup`, created on the first entity of the registry if absent. */
ecs::CInkSetup& ensureInkSetup(entt::registry& reg, entt::entity owner);

} // namespace color
} // namespace rigkit
