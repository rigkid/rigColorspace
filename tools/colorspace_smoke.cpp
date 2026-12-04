#include "ColorConvert.h"
#include "ColorHarmony.h"
#include "ColorIcc.h"
#include "ColorLut.h"
#include "ColorProfiles.h"
#include "ColorSeparation.h"
#include "ColorTheory.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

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

	std::printf("colorspace_smoke ok\n");
	return 0;
}
