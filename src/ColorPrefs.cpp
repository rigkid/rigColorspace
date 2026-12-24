#include "ColorPrefs.h"

#include "ColorProfiles.h"

#include <algorithm>
#include <filesystem>
#include <set>

namespace rigkit {
namespace color {
namespace {

constexpr const char* kRgbTokens[] = {"srgb", "display-p3", "adobe-rgb"};
constexpr const char* kCmykTokens[] = {"pso-coated-v3", "pso-uncoated-v3"};
constexpr const char* kIntentNames[] = {"Perceptual", "Relative colorimetric", "Saturation",
										"Absolute colorimetric"};

bool contains(const std::vector<std::string>& list, const std::string& value) {
	return std::find(list.begin(), list.end(), value) != list.end();
}

void pointersOf(const std::vector<std::string>& labels, std::vector<const char*>& out) {
	out.clear();
	out.reserve(labels.size());
	for (const auto& label : labels) {
		out.push_back(label.c_str());
	}
}

} // namespace

ColorManagementPrefs::ColorManagementPrefs() {
	m_rescanAction = [this]() { rescan(); };
}

RenderingIntent ColorManagementPrefs::renderingIntent() const {
	return static_cast<RenderingIntent>(std::clamp(intent, 0, 3));
}

void ColorManagementPrefs::rescan() {
	namespace fs = std::filesystem;
	m_rgbScan.clear();
	m_cmykScan.clear();

	// Files a token already names are listed by token, not twice.
	std::set<std::string> named;
	for (const char* token : kRgbTokens) {
		named.insert(resolveWellKnownProfile(token));
	}
	for (const char* token : kCmykTokens) {
		named.insert(resolveWellKnownProfile(token));
	}

	const fs::path root = profilesRoot();
	for (const std::string& absolute : listProfiles()) {
		if (named.count(absolute) != 0) {
			continue;
		}
		const ProfileSpace space = profileSpace(absolute);
		if (space != ProfileSpace::Rgb && space != ProfileSpace::Cmyk) {
			continue;
		}
		std::error_code ec;
		const std::string relative = fs::relative(fs::path(absolute), root, ec).generic_string();
		if (ec || relative.empty()) {
			continue;
		}
		(space == ProfileSpace::Rgb ? m_rgbScan : m_cmykScan).push_back(relative);
	}
	std::sort(m_rgbScan.begin(), m_rgbScan.end());
	std::sort(m_cmykScan.begin(), m_cmykScan.end());

	m_scannedRoot = profilesRoot();
	m_scanned = true;
	++m_scanVersion;
}

void ColorManagementPrefs::rebuildLabels() {
	const std::string key = std::to_string(m_scanVersion) + '\n' + rgbProfile + '\n' + cmykProfile;
	if (key == m_labelKey) {
		return;
	}
	m_labelKey = key;

	m_rgbLabels.assign(std::begin(kRgbTokens), std::end(kRgbTokens));
	m_rgbLabels.insert(m_rgbLabels.end(), m_rgbScan.begin(), m_rgbScan.end());
	if (!rgbProfile.empty() && !contains(m_rgbLabels, rgbProfile)) {
		m_rgbLabels.push_back(rgbProfile);
	}

	m_cmykLabels.assign(1, kAppDefaultProfile);
	for (const char* token : kCmykTokens) {
		if (!resolveWellKnownProfile(token).empty()) {
			m_cmykLabels.push_back(token);
		}
	}
	m_cmykLabels.insert(m_cmykLabels.end(), m_cmykScan.begin(), m_cmykScan.end());
	if (!cmykProfile.empty() && !contains(m_cmykLabels, cmykProfile)) {
		m_cmykLabels.push_back(cmykProfile);
	}

	pointersOf(m_rgbLabels, m_rgbPtrs);
	pointersOf(m_cmykLabels, m_cmykPtrs);
}

std::vector<sProp> ColorManagementPrefs::GetProperties() {
	if (!m_scanned || m_scannedRoot != profilesRoot()) {
		rescan();
	}
	rebuildLabels();
	return {{0, "Profiles Folder", EPT_STRING, &profilesFolder},
			{1, "Default RGB Profile", EPT_STRING, &rgbProfile, m_rgbPtrs.data(),
			 static_cast<int>(m_rgbPtrs.size())},
			{2, "Default CMYK Profile", EPT_STRING, &cmykProfile, m_cmykPtrs.data(),
			 static_cast<int>(m_cmykPtrs.size())},
			{3, "Rendering Intent", EPT_ENUM, &intent, kIntentNames, 4},
			{4, "Rescan Profiles", EPT_BUTTON, &m_rescanAction}};
}

void ColorManagementPrefs::applyChanged() {
	if (cmykProfile == kAppDefaultProfile) {
		cmykProfile.clear();
	}
	if (rgbProfile.empty()) {
		rgbProfile = "srgb";
	}
	intent = std::clamp(intent, 0, 3);
	setUserProfilesRoot(profilesFolder);
}

ColorManagementPrefs& colorPrefs() {
	static ColorManagementPrefs prefs;
	return prefs;
}

const ColorConverter& preferredConverter() {
	static std::string key;
	static ColorConverter converter;
	const ColorManagementPrefs& prefs = colorPrefs();
	const std::string rgb = resolveProfileId(prefs.rgbProfile);
	const std::string cmyk = resolveProfileId(prefs.cmykProfile);
	const RenderingIntent intent = prefs.renderingIntent();
	const std::string next = rgb + '\n' + cmyk + '\n' + std::to_string(static_cast<int>(intent));
	if (next != key) {
		converter = ColorConverter(rgb, cmyk, intent);
		key = next;
	}
	return converter;
}

const ColorConverter& converterForDocument(std::string_view rgbProfileId,
										   std::string_view cmykProfileId,
										   std::string_view intentLiteral) {
	static std::string key;
	static ColorConverter converter;
	const ColorManagementPrefs& prefs = colorPrefs();

	std::string rgb = resolveProfileId(rgbProfileId);
	if (rgb.empty()) {
		rgb = resolveProfileId(prefs.rgbProfile);
	}
	std::string cmyk = resolveProfileId(cmykProfileId);
	if (cmyk.empty()) {
		cmyk = resolveProfileId(prefs.cmykProfile);
	}
	const RenderingIntent intent =
		intentLiteral.empty() ? prefs.renderingIntent() : parseRenderingIntent(intentLiteral);

	const std::string next = rgb + '\n' + cmyk + '\n' + std::to_string(static_cast<int>(intent));
	if (next != key) {
		converter = ColorConverter(rgb, cmyk, intent);
		key = next;
	}
	return converter;
}

} // namespace color
} // namespace rigkit
