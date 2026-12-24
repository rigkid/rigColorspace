#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace rigkit {
namespace color {

/**
 * @brief Set the host's default ICC profiles root (a myProfiles-style tree).
 * @details Empty until called. Apps call this once for the profiles they ship. A root
 * the user chose in Preferences (`setUserProfilesRoot`) wins over it. Well-known tokens
 * and `resolveProfileId` resolve under the effective root.
 */
void setProfilesRoot(std::string path);

/**
 * @brief Set the user's own ICC profiles root from Preferences.
 * @details Empty means "no override": the host default from `setProfilesRoot` applies.
 */
void setUserProfilesRoot(std::string path);

/** @brief Effective ICC profiles root: the user's, else the host default (empty when neither). */
const std::string& profilesRoot();

/**
 * @brief Resolve a well-known token to an absolute ICC path under the profiles root.
 * @details Tokens: srgb, adobe-rgb, eci-rgb-v2, display-p3, pso-coated-v3,
 * pso-uncoated-v3. Returns empty when the root is unset or the file is missing.
 */
std::string resolveWellKnownProfile(std::string_view token);

/**
 * @brief Resolve a profile id to an absolute ICC path.
 * @details @p id is a well-known token, a path relative to the profiles root (what the
 * Preferences dropdowns store), or an absolute path. Returns empty when nothing readable
 * matches. An empty @p id resolves to empty.
 */
std::string resolveProfileId(std::string_view id);

/** @brief Recursive `*.icc` / `*.icm` paths under the profiles root (absolute). */
std::vector<std::string> listProfiles();

/** @brief Colour space an ICC profile describes, from its header. */
enum class ProfileSpace { Rgb, Cmyk, Gray, Other };

/** @brief Read the data colour space from the ICC header at @p path; `Other` when unreadable. */
ProfileSpace profileSpace(const std::string& path);

} // namespace color
} // namespace rigkit
