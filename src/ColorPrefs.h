#pragma once

#include "ecs/PropertyReflection.h"
#include "ColorConverter.h"
#include "ColorIcc.h"

#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace rigkit {
namespace color {

/** @brief Dropdown label meaning "no profile chosen here; the app supplies its own". */
inline constexpr const char* kAppDefaultProfile = "(app default)";

/**
 * @brief Colour-management preferences (Preferences > Color Management).
 * @details Plain POD persisted by `MSettings` through `GetProperties()`. The profile
 * fields are string combos: `GetProperties()` lists the well-known tokens and every ICC
 * file found under the profiles folder, split by the colour space in each file's header,
 * so the generic Preferences panel draws real dropdowns with no UI code here. A stored
 * value no longer on disk stays in its list so the combo never shows a different profile
 * than the one in use.
 *
 * Profile ids are well-known tokens (`ColorProfiles.h`) or paths relative to the
 * profiles folder; resolve them with `resolveProfileId`. These are the defaults for
 * new documents and for pickers that have no document; a document's own assignment
 * (`CProject`) wins. Does not touch any open document.
 */
struct ColorManagementPrefs {
	std::string profilesFolder; ///< User ICC folder; empty uses the app's default tree.
	std::string rgbProfile = "srgb";
	std::string cmykProfile; ///< Empty = app default.
	int intent = static_cast<int>(RenderingIntent::RelativeColorimetric);

	ColorManagementPrefs();

	/** @brief Editor metadata. Rebuilds the profile dropdowns only when something changed. */
	std::vector<sProp> GetProperties();

	/** @brief Re-read the profiles folder (also the "Rescan Profiles" button). */
	void rescan();

	/** @brief Normalise edited values and push the folder into `ColorProfiles`. */
	void applyChanged();

	RenderingIntent renderingIntent() const;

  private:
	void rebuildLabels();

	bool m_scanned = false;
	std::string m_scannedRoot;
	int m_scanVersion = 0;
	std::vector<std::string> m_rgbScan;
	std::vector<std::string> m_cmykScan;
	std::string m_labelKey;
	std::vector<std::string> m_rgbLabels;
	std::vector<std::string> m_cmykLabels;
	std::vector<const char*> m_rgbPtrs;
	std::vector<const char*> m_cmykPtrs;
	std::function<void()> m_rescanAction;
};

/** @brief The one live preferences struct the pack registers with `MSettings`. */
ColorManagementPrefs& colorPrefs();

/**
 * @brief Converter for the preferred RGB and CMYK profiles and intent.
 * @details Reopens the transforms only when the resolved profiles or intent change.
 * Falls back to the simple bridge while no CMYK profile resolves. A document's own
 * converter should be preferred when one exists.
 */
const ColorConverter& preferredConverter();

/**
 * @brief Converter for a document's colour profiles, falling back to the preferences.
 * @details Each argument is what `CProject` stores: @p rgbProfileId is `untaggedRgbProfile`
 * (a token or path), @p cmykProfileId is `outputProfile`, @p intentLiteral is
 * `renderingIntent`. An empty or unresolvable profile uses the matching
 * `colorPrefs()` value, so a document without profiles behaves like `preferredConverter()`.
 * Reopens the transforms only when the resolved pair or intent changes. The reference stays
 * valid until the next call with different values. Does not own or read the document.
 */
const ColorConverter& converterForDocument(std::string_view rgbProfileId,
										   std::string_view cmykProfileId,
										   std::string_view intentLiteral);

} // namespace color
} // namespace rigkit
