#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace rigkit {
namespace color {

/**
 * @brief Set the absolute root holding a myProfiles (or compatible) ICC tree.
 * @details Empty until called. Well-known tokens resolve under this path.
 */
void setProfilesRoot(std::string path);

/** @brief Current ICC profiles root directory (empty when unset). */
const std::string& profilesRoot();

/**
 * @brief Resolve a well-known token to an absolute ICC path under the profiles root.
 * @details Tokens: srgb, adobe-rgb, eci-rgb-v2, display-p3, pso-coated-v3,
 * pso-uncoated-v3. Returns empty when the root is unset or the file is missing.
 */
std::string resolveWellKnownProfile(std::string_view token);

/** @brief Recursive `*.icc` / `*.icm` paths under the profiles root (absolute). */
std::vector<std::string> listProfiles();

} // namespace color
} // namespace rigkit
