#include "ColorHarmony.h"

#include "ColorConvert.h"
#include "ColorTheory.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace rigkit {
namespace color {
namespace {

/// Below this saturation a colour has no hue worth rotating.
constexpr float kAchromatic = 8.f / 255.f;

glm::vec4 fromHsv(const glm::vec3& hsv, float alpha) {
	const glm::vec3 rgb = hsvToRgb(hsv);
	return {rgb.r, rgb.g, rgb.b, alpha};
}

glm::vec3 hsvOf(const glm::vec4& rgba) {
	return rgbToHsv({rgba.r, rgba.g, rgba.b});
}

} // namespace

glm::vec4 shiftHue(const glm::vec4& rgba, float degrees) {
	glm::vec3 hsv = hsvOf(rgba);
	hsv.x = std::fmod(std::fmod(hsv.x + degrees, 360.f) + 360.f, 360.f);
	return fromHsv(hsv, rgba.a);
}

glm::vec4 adjustSaturation(const glm::vec4& rgba, float factor) {
	glm::vec3 hsv = hsvOf(rgba);
	hsv.y = std::clamp(hsv.y * factor, 0.f, 1.f);
	return fromHsv(hsv, rgba.a);
}

glm::vec4 adjustBrightness(const glm::vec4& rgba, float factor) {
	glm::vec3 hsv = hsvOf(rgba);
	hsv.z = std::clamp(hsv.z * factor, 0.f, 1.f);
	return fromHsv(hsv, rgba.a);
}

glm::vec4 complementary(const glm::vec4& rgba) {
	const glm::vec3 rgb{rgba.r, rgba.g, rgba.b};
	if (isNeutralGrey(rgb) || hsvOf(rgba).y < kAchromatic) {
		const float target = greyValuePercent(rgb) < 50.f ? 1.f : 0.f;
		return {target, target, target, rgba.a};
	}
	return shiftHue(rgba, 180.f);
}

std::vector<glm::vec4> triadic(const glm::vec4& rgba) {
	return {shiftHue(rgba, 120.f), shiftHue(rgba, 240.f)};
}

std::vector<glm::vec4> tetradic(const glm::vec4& rgba) {
	return {shiftHue(rgba, 90.f), shiftHue(rgba, 180.f), shiftHue(rgba, 270.f)};
}

std::vector<glm::vec4> analogous(const glm::vec4& rgba, float degrees) {
	return {shiftHue(rgba, -degrees), shiftHue(rgba, degrees)};
}

std::vector<glm::vec4> splitComplementary(const glm::vec4& rgba) {
	return {shiftHue(rgba, 150.f), shiftHue(rgba, 210.f)};
}

std::vector<glm::vec4> monochromatic(const glm::vec4& rgba, int count) {
	std::vector<glm::vec4> out;
	if (count <= 0) {
		return out;
	}
	const glm::vec3 hsv = hsvOf(rgba);
	out.reserve(static_cast<size_t>(count));
	for (int i = 1; i <= count; ++i) {
		const float factor = 0.3f + 0.7f * static_cast<float>(i) / static_cast<float>(count);
		glm::vec3 step = hsv;
		step.y = std::clamp(hsv.y * factor, 0.f, 1.f);
		step.z = std::clamp(hsv.z * (0.5f + factor * 0.5f), 0.f, 1.f);
		out.push_back(fromHsv(step, rgba.a));
	}
	return out;
}

std::vector<glm::vec4> harmonyOf(const glm::vec4& rgba, Harmony harmony) {
	switch (harmony) {
	case Harmony::Complementary:
		return {complementary(rgba)};
	case Harmony::Triadic:
		return triadic(rgba);
	case Harmony::Tetradic:
		return tetradic(rgba);
	case Harmony::Analogous:
		return analogous(rgba);
	case Harmony::SplitComplementary:
		return splitComplementary(rgba);
	case Harmony::Monochromatic:
		return monochromatic(rgba);
	}
	return {};
}

const char* harmonyName(Harmony harmony) {
	switch (harmony) {
	case Harmony::Complementary:
		return "Complementary";
	case Harmony::Triadic:
		return "Triadic";
	case Harmony::Tetradic:
		return "Tetradic";
	case Harmony::Analogous:
		return "Analogous";
	case Harmony::SplitComplementary:
		return "Split Complementary";
	case Harmony::Monochromatic:
		return "Monochromatic";
	}
	return "Harmony";
}

int appendHarmony(ecs::CSwatchLibrary& library, int index, Harmony harmony) {
	if (index < 0 || index >= static_cast<int>(library.swatches.size())) {
		return 0;
	}
	const ecs::CSwatch source = library.swatches[static_cast<size_t>(index)];
	const std::vector<glm::vec4> colors = harmonyOf(source.color.rgba, harmony);
	const std::string label = harmonyName(harmony);
	const bool numbered = colors.size() > 1;

	for (size_t i = 0; i < colors.size(); ++i) {
		ecs::CSwatch swatch;
		swatch.name = source.name + " (" + label;
		if (numbered) {
			swatch.name += " " + std::to_string(i + 1);
		}
		swatch.name += ")";
		swatch.color = source.color;
		swatch.color.model = static_cast<int>(ecs::ColorModel::RGB);
		swatch.color.rgba = colors[i];
		swatch.gradientIndex = -1;
		syncFromRgb(swatch.color);
		library.swatches.push_back(std::move(swatch));
	}
	return static_cast<int>(colors.size());
}

} // namespace color
} // namespace rigkit
