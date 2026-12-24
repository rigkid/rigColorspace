#include "ColorConvert.h"
#include "ColorConverter.h"
#include "ColorHarmony.h"
#include "ColorIcc.h"
#include "ColorLut.h"
#include "ColorPrefs.h"
#include "ColorProfiles.h"
#include "ColorSeparation.h"
#include "ColorSerializers.h"
#include "ColorTheory.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

bool nearEq(float a, float b, float eps = 1e-3f) {
	return std::fabs(a - b) <= eps;
}

} // namespace

int main() {
	using namespace rigkit;

	ecs::CColor blackRgb{};
	blackRgb.model = static_cast<int>(ecs::ColorModel::RGB);
	blackRgb.rgba = {0.f, 0.f, 0.f, 1.f};
	color::syncFromRgb(blackRgb);
	if (!nearEq(blackRgb.cmyk.w, 1.f) || !nearEq(blackRgb.cmyk.x, 0.f)) {
		std::fprintf(stderr, "colorspace_smoke: black RGB -> CMYK failed\n");
		return 1;
	}

	ecs::CColor cyan{};
	cyan.model = static_cast<int>(ecs::ColorModel::CMYK);
	cyan.cmyk = {1.f, 0.f, 0.f, 0.f};
	color::syncFromCmyk(cyan);
	if (!nearEq(cyan.rgba.r, 0.f) || !nearEq(cyan.rgba.g, 1.f) || !nearEq(cyan.rgba.b, 1.f)) {
		std::fprintf(stderr, "colorspace_smoke: cyan CMYK -> RGB failed\n");
		return 1;
	}

	ecs::CColor mid{};
	mid.model = static_cast<int>(ecs::ColorModel::RGB);
	mid.rgba = {0.5f, 0.25f, 0.75f, 1.f};
	color::syncFromRgb(mid);
	const glm::vec4 cmyk = mid.cmyk;
	color::syncFromCmyk(mid);
	color::syncFromRgb(mid);
	if (!nearEq(mid.cmyk.x, cmyk.x, 2e-2f) || !nearEq(mid.cmyk.y, cmyk.y, 2e-2f) ||
		!nearEq(mid.cmyk.z, cmyk.z, 2e-2f) || !nearEq(mid.cmyk.w, cmyk.w, 2e-2f)) {
		std::fprintf(stderr, "colorspace_smoke: RGB/CMYK sync drifted too far\n");
		return 1;
	}

	// HSV round-trip through a saturated hue.
	const glm::vec3 orange{0.96f, 0.58f, 0.22f};
	const glm::vec3 hsv = color::rgbToHsv(orange);
	const glm::vec3 back = color::hsvToRgb(hsv);
	if (!nearEq(back.r, orange.r) || !nearEq(back.g, orange.g) || !nearEq(back.b, orange.b)) {
		std::fprintf(stderr, "colorspace_smoke: RGB -> HSV -> RGB drifted\n");
		return 1;
	}

	// Grey value and contrast against the WCAG anchors.
	if (!nearEq(color::greyValuePercent({1.f, 1.f, 1.f}), 100.f, 1e-2f) ||
		!nearEq(color::greyValuePercent({0.f, 0.f, 0.f}), 0.f, 1e-2f)) {
		std::fprintf(stderr, "colorspace_smoke: grey value endpoints wrong\n");
		return 1;
	}
	const float blackOnWhite = color::contrastRatio({0.f, 0.f, 0.f}, {1.f, 1.f, 1.f});
	if (!nearEq(blackOnWhite, 21.f, 1e-2f) || !color::meetsContrastAAA(blackOnWhite)) {
		std::fprintf(stderr, "colorspace_smoke: contrast ratio wrong\n");
		return 1;
	}
	if (!color::isNeutralGrey({0.5f, 0.5f, 0.5f}) || color::isNeutralGrey(orange)) {
		std::fprintf(stderr, "colorspace_smoke: neutral grey detection wrong\n");
		return 1;
	}

	// Lab: white sits at L* 100 with no chroma.
	const glm::vec3 lab = color::toLab({1.f, 1.f, 1.f});
	if (!nearEq(lab.x, 100.f, 1e-1f) || !nearEq(lab.y, 0.f, 1e-1f) || !nearEq(lab.z, 0.f, 1e-1f)) {
		std::fprintf(stderr, "colorspace_smoke: Lab white failed\n");
		return 1;
	}

	// Retargeting grey value hits the requested percentage.
	const glm::vec4 dimmed = color::withGreyValuePercent({orange.r, orange.g, orange.b, 1.f}, 20.f);
	if (!nearEq(color::greyValuePercent({dimmed.r, dimmed.g, dimmed.b}), 20.f, 0.5f)) {
		std::fprintf(stderr, "colorspace_smoke: withGreyValuePercent missed target\n");
		return 1;
	}

	// Complement of a hue is 180 degrees away; complement of grey flips by luminance.
	const glm::vec4 comp = color::complementary({orange.r, orange.g, orange.b, 1.f});
	const float compHue = color::rgbToHsv({comp.r, comp.g, comp.b}).x;
	if (!nearEq(std::fabs(compHue - hsv.x), 180.f, 1.f)) {
		std::fprintf(stderr, "colorspace_smoke: complementary hue wrong\n");
		return 1;
	}
	const glm::vec4 darkComp = color::complementary({0.1f, 0.1f, 0.1f, 1.f});
	if (!nearEq(darkComp.r, 1.f) || !nearEq(darkComp.b, 1.f)) {
		std::fprintf(stderr, "colorspace_smoke: grey complementary should flip to white\n");
		return 1;
	}

	if (color::triadic({orange.r, orange.g, orange.b, 1.f}).size() != 2 ||
		color::tetradic({orange.r, orange.g, orange.b, 1.f}).size() != 3 ||
		color::monochromatic({orange.r, orange.g, orange.b, 1.f}, 4).size() != 4) {
		std::fprintf(stderr, "colorspace_smoke: harmony counts wrong\n");
		return 1;
	}

	// Library harmony appends named swatches with both lanes filled.
	ecs::CSwatchLibrary lib;
	ecs::CSwatch base;
	base.name = "Cyan";
	base.color.rgba = {0.f, 1.f, 1.f, 1.f};
	color::syncFromRgb(base.color);
	lib.swatches.push_back(base);

	if (color::appendHarmony(lib, 0, color::Harmony::Triadic) != 2 || lib.swatches.size() != 3) {
		std::fprintf(stderr, "colorspace_smoke: appendHarmony count wrong\n");
		return 1;
	}
	if (lib.swatches[1].name != "Cyan (Triadic 1)") {
		std::fprintf(stderr, "colorspace_smoke: appendHarmony name wrong: %s\n",
					 lib.swatches[1].name.c_str());
		return 1;
	}
	if (color::appendHarmony(lib, 99, color::Harmony::Triadic) != 0) {
		std::fprintf(stderr, "colorspace_smoke: appendHarmony ignored range check\n");
		return 1;
	}

	// Separation: black is all key, red takes magenta plus yellow at full coverage.
	const auto blackInks = color::separateCmyk({0.f, 0.f, 0.f});
	if (!nearEq(blackInks[3].coverage, 1.f) || !nearEq(blackInks[0].coverage, 0.f) ||
		blackInks[3].rgb != color::kProcessKey) {
		std::fprintf(stderr, "colorspace_smoke: black separation wrong\n");
		return 1;
	}
	const auto redInks = color::separateCmyk({1.f, 0.f, 0.f});
	if (!nearEq(redInks[0].coverage, 0.f) || !nearEq(redInks[1].coverage, 1.f) ||
		!nearEq(redInks[2].coverage, 1.f) || !nearEq(redInks[3].coverage, 0.f)) {
		std::fprintf(stderr, "colorspace_smoke: red separation wrong\n");
		return 1;
	}
	// Strength is a floor, not a normaliser: zero still lays down a tenth of the ink.
	if (!nearEq(color::separateCmyk({0.5f, 0.5f, 0.5f}, 0.f)[3].coverage, 0.05f)) {
		std::fprintf(stderr, "colorspace_smoke: separation strength floor wrong\n");
		return 1;
	}

	if (color::parseRenderingIntent("perceptual") != color::RenderingIntent::Perceptual ||
		color::parseRenderingIntent("") != color::RenderingIntent::RelativeColorimetric) {
		std::fprintf(stderr, "colorspace_smoke: rendering intent parse wrong\n");
		return 1;
	}
	// Empty profiles must fall back to the heuristic bridge (no crash, no lcms).
	const glm::vec4 viaIcc =
		color::rgbToCmykIcc({1.f, 0.f, 0.f}, {}, {}, color::RenderingIntent::RelativeColorimetric);
	const glm::vec4 viaHeuristic = color::rgbToCmyk({1.f, 0.f, 0.f});
	if (!nearEq(viaIcc.x, viaHeuristic.x) || !nearEq(viaIcc.y, viaHeuristic.y) ||
		!nearEq(viaIcc.z, viaHeuristic.z) || !nearEq(viaIcc.w, viaHeuristic.w)) {
		std::fprintf(stderr, "colorspace_smoke: empty-profile ICC fallback drifted\n");
		return 1;
	}

	// LUT cache key stays deterministic; unset profile root resolves empty.
	const std::string keyA = color::colourLutKey("proof", "a.icc", "b.icc", "", "rel");
	const std::string keyB = color::colourLutKey("proof", "a.icc", "b.icc", "", "rel");
	if (keyA.empty() || keyA != keyB) {
		std::fprintf(stderr, "colorspace_smoke: colourLutKey unstable\n");
		return 1;
	}
	color::setProfilesRoot({});
	if (!color::profilesRoot().empty() || !color::resolveWellKnownProfile("srgb").empty()) {
		std::fprintf(stderr, "colorspace_smoke: unset profiles root should resolve empty\n");
		return 1;
	}

	// Converter without profiles is the simple bridge in both directions, and CColor
	// casts to its RGB preview.
	{
		const color::ColorConverter bridge;
		ecs::CColor c{};
		c.rgba = {0.2f, 0.4f, 0.6f, 0.5f};
		bridge.syncFromRgb(c);
		const glm::vec4 expect = color::rgbToCmyk({0.2f, 0.4f, 0.6f});
		if (bridge.usesIcc() || !nearEq(c.cmyk.x, expect.x) || !nearEq(c.cmyk.w, expect.w) ||
			!nearEq(c.rgba.a, 0.5f)) {
			std::fprintf(stderr, "colorspace_smoke: bridge converter wrong\n");
			return 1;
		}
		const glm::vec4 asVec = static_cast<glm::vec4>(c);
		if (asVec != c.rgba) {
			std::fprintf(stderr, "colorspace_smoke: CColor vec4 cast wrong\n");
			return 1;
		}
		const color::ColorConverter missing("no-such-rgb.icc", "no-such-cmyk.icc");
		if (missing.usesIcc()) {
			std::fprintf(stderr, "colorspace_smoke: unreadable profiles should use the bridge\n");
			return 1;
		}
	}

	// Profile-backed converter: needs a real RGB + CMYK pair, so only runs when
	// RIGCOLORSPACE_TEST_ICC_DIR points at a folder holding sRGB.icc and
	// ISOcoated_v2_eci.icc (Relay ships both under data/icc).
	if (const char* dir = std::getenv("RIGCOLORSPACE_TEST_ICC_DIR")) {
		const std::string base = std::string(dir) + "/";
		const color::ColorConverter icc(base + "sRGB.icc", base + "ISOcoated_v2_eci.icc");
		if (!icc.usesIcc()) {
			std::fprintf(stderr, "colorspace_smoke: could not open ICC pair in %s\n", dir);
			return 1;
		}
		const glm::vec4 grey = icc.toCmyk({0.5f, 0.5f, 0.5f});
		const glm::vec4 white = icc.toCmyk({1.f, 1.f, 1.f});
		const glm::vec4 nearWhite = icc.toCmyk({0.995f, 0.995f, 0.995f});
		const glm::vec4 black = icc.toCmyk({0.f, 0.f, 0.f});
		// A mid grey is a part-inked colour, not clamped to full ink (0-100 scale slip).
		if (grey.w <= 0.1f || grey.w >= 0.9f || grey.x + grey.y + grey.z + grey.w > 2.5f) {
			std::fprintf(stderr, "colorspace_smoke: ICC grey out of range\n");
			return 1;
		}
		if (white.x + white.y + white.z + white.w > 0.05f) {
			std::fprintf(stderr, "colorspace_smoke: ICC white should be bare paper\n");
			return 1;
		}
		// Under 1% ink everywhere: must stay a faint tint.
		if (nearWhite.x + nearWhite.y + nearWhite.z + nearWhite.w > 0.1f) {
			std::fprintf(stderr, "colorspace_smoke: ICC near-white tint misread as heavy ink\n");
			return 1;
		}
		const float blackInk = black.x + black.y + black.z + black.w;
		if (black.w < 0.7f || blackInk > 4.f) {
			std::fprintf(stderr, "colorspace_smoke: ICC black wrong\n");
			return 1;
		}
		// Pure cyan ink previews as a saturated cyan (it sits outside sRGB, so it does
		// not round-trip to full C; that is the profile talking, not a bug).
		const glm::vec3 cyanRgb = icc.toRgb({1.f, 0.f, 0.f, 0.f});
		if (cyanRgb.r > 0.3f || cyanRgb.b < 0.5f) {
			std::fprintf(stderr, "colorspace_smoke: ICC cyan ink preview wrong\n");
			return 1;
		}
		// An in-gamut tint comes back close to itself.
		const glm::vec4 tint{0.4f, 0.3f, 0.3f, 0.1f};
		const glm::vec4 again = icc.toCmyk(icc.toRgb(tint));
		if (!nearEq(again.x, tint.x, 0.05f) || !nearEq(again.y, tint.y, 0.05f) ||
			!nearEq(again.z, tint.z, 0.05f) || !nearEq(again.w, tint.w, 0.05f)) {
			std::fprintf(stderr, "colorspace_smoke: ICC tint round trip drifted\n");
			return 1;
		}
		// The converter and the one-shot helper agree.
		const glm::vec4 oneShot = color::rgbToCmykIcc({0.5f, 0.5f, 0.5f}, base + "sRGB.icc",
													  base + "ISOcoated_v2_eci.icc");
		if (!nearEq(oneShot.w, grey.w, 1e-2f)) {
			std::fprintf(stderr, "colorspace_smoke: converter disagrees with rgbToCmykIcc\n");
			return 1;
		}
		// Preferences: dropdowns list the scanned profiles, and the chosen pair drives
		// the preferred converter.
		{
			auto& prefs = color::colorPrefs();
			prefs.profilesFolder = dir;
			prefs.rgbProfile = "sRGB.icc";
			prefs.cmykProfile = "ISOcoated_v2_eci.icc";
			prefs.applyChanged();
			prefs.rescan();
			const auto props = prefs.GetProperties();
			const auto listed = [](const sProp& p, const char* label) {
				for (int i = 0; i < p.enumCount; ++i) {
					if (std::string(p.enumNames[i]) == label) {
						return true;
					}
				}
				return false;
			};
			if (props.size() != 5 || !listed(props[1], "sRGB.icc") ||
				!listed(props[2], "ISOcoated_v2_eci.icc") ||
				!listed(props[2], color::kAppDefaultProfile) ||
				listed(props[1], "ISOcoated_v2_eci.icc")) {
				std::fprintf(stderr, "colorspace_smoke: preference dropdowns wrong\n");
				return 1;
			}
			if (!color::preferredConverter().usesIcc()) {
				std::fprintf(stderr, "colorspace_smoke: preferred converter should use ICC\n");
				return 1;
			}
			// A stored profile that left the disk stays selectable.
			prefs.cmykProfile = "gone.icc";
			if (!listed(prefs.GetProperties()[2], "gone.icc")) {
				std::fprintf(stderr,
							 "colorspace_smoke: missing stored profile dropped from list\n");
				return 1;
			}
			prefs.profilesFolder.clear();
			prefs.rgbProfile = "srgb";
			prefs.cmykProfile = color::kAppDefaultProfile;
			prefs.applyChanged();
			if (!prefs.cmykProfile.empty()) {
				std::fprintf(stderr, "colorspace_smoke: app default should normalise to empty\n");
				return 1;
			}
		}
		std::printf("colorspace_smoke: ICC converter ok\n");
	} else {
		std::printf("colorspace_smoke: ICC converter skipped (set RIGCOLORSPACE_TEST_ICC_DIR)\n");
	}

	// Solid paint wire format: a CMYK colour survives write then read, including CMYK white
	// (all-zero inks), and a legacy array form still loads.
	{
		ecs::CColor white{};
		white.model = static_cast<int>(ecs::ColorModel::CMYK);
		white.cmyk = {0.f, 0.f, 0.f, 0.f};
		white.rgba = {1.f, 1.f, 1.f, 1.f};
		project::ordered_json j;
		color::writeColorJson(j, white);
		ecs::CColor back{};
		color::readColorJson(back, j);
		if (back.model != static_cast<int>(ecs::ColorModel::CMYK)) {
			std::fprintf(stderr, "colorspace_smoke: CMYK white lost its model on round trip\n");
			return 1;
		}

		ecs::CColor rgbOnly = ecs::CColor::fromRgba({0.2f, 0.4f, 0.6f, 1.f});
		project::ordered_json jr;
		color::writeColorJson(jr, rgbOnly);
		ecs::CColor rgbBack{};
		color::readColorJson(rgbBack, jr);
		if (rgbBack.model != static_cast<int>(ecs::ColorModel::RGB) || !(rgbBack == rgbOnly)) {
			std::fprintf(stderr, "colorspace_smoke: RGB colour changed on round trip\n");
			return 1;
		}

		ecs::CColor cmykInk{};
		cmykInk.model = static_cast<int>(ecs::ColorModel::CMYK);
		cmykInk.cmyk = {0.1f, 0.7f, 0.2f, 0.05f};
		color::syncFromCmyk(cmykInk);
		project::ordered_json jc;
		color::writeColorJson(jc, cmykInk);
		ecs::CColor cmykBack{};
		color::readColorJson(cmykBack, jc);
		if (cmykBack.model != static_cast<int>(ecs::ColorModel::CMYK) ||
			!nearEq(cmykBack.cmyk.y, 0.7f) || !nearEq(cmykBack.cmyk.w, 0.05f)) {
			std::fprintf(stderr, "colorspace_smoke: CMYK lane lost on round trip\n");
			return 1;
		}
	}

	// A document with no profiles uses the preference converter.
	{
		const color::ColorConverter& docConv = color::converterForDocument("", "", "");
		const glm::vec4 a = docConv.toCmyk({0.5f, 0.25f, 0.75f});
		const glm::vec4 b = color::preferredConverter().toCmyk({0.5f, 0.25f, 0.75f});
		if (!nearEq(a.x, b.x) || !nearEq(a.y, b.y) || !nearEq(a.z, b.z) || !nearEq(a.w, b.w)) {
			std::fprintf(stderr, "colorspace_smoke: converterForDocument fallback differs\n");
			return 1;
		}
		const auto inks = color::separateInks({0.f, 0.f, 0.f, 1.f});
		if (!nearEq(inks[3].coverage, 1.f) || !nearEq(inks[0].coverage, 0.f)) {
			std::fprintf(stderr, "colorspace_smoke: separateInks wrong\n");
			return 1;
		}
	}

	std::printf("colorspace_smoke ok\n");
	return 0;
}
