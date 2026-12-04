#include "ColorTheory.h"

#include <algorithm>
#include <cmath>
#include "ColorConvert.h"

namespace rigkit {
namespace color {
namespace {

float cl01(float v) {
	return std::clamp(v, 0.f, 1.f);
}

float srgbToLinear(float c) {
	c = cl01(c);
	if (c <= 0.04045f) {
		return c / 12.92f;
	}
	return std::pow((c + 0.055f) / 1.055f, 2.4f);
}

} // namespace

float relativeLuminance(const glm::vec3& rgb) {
	const float r = srgbToLinear(rgb.r);
	const float g = srgbToLinear(rgb.g);
	const float b = srgbToLinear(rgb.b);
	return 0.2126f * r + 0.7152f * g + 0.0722f * b;
}

float greyValuePercent(const glm::vec3& rgb) {
	return std::clamp(relativeLuminance(rgb) * 100.f, 0.f, 100.f);
}

float greyValueSimple(const glm::vec3& rgb) {
	const float y = 0.299f * cl01(rgb.r) + 0.587f * cl01(rgb.g) + 0.114f * cl01(rgb.b);
	return std::clamp(y * 100.f, 0.f, 100.f);
}

bool isNeutralGrey(const glm::vec3& rgb, float channelEpsilon) {
	return std::fabs(rgb.r - rgb.g) <= channelEpsilon &&
		   std::fabs(rgb.g - rgb.b) <= channelEpsilon && std::fabs(rgb.r - rgb.b) <= channelEpsilon;
}

glm::vec4 toGreyEquivalent(const glm::vec4& rgba) {
	const float grey = greyValuePercent({rgba.r, rgba.g, rgba.b}) / 100.f;
	return {grey, grey, grey, rgba.a};
}

float contrastRatio(const glm::vec3& a, const glm::vec3& b) {
	float high = relativeLuminance(a);
	float low = relativeLuminance(b);
	if (high < low) {
		std::swap(high, low);
	}
	return (high + 0.05f) / (low + 0.05f);
}

bool meetsContrastAA(float ratio) {
	return ratio >= 4.5f;
}

bool meetsContrastAAA(float ratio) {
	return ratio >= 7.f;
}

glm::vec3 toLab(const glm::vec3& rgb) {
	const float r = srgbToLinear(rgb.r);
	const float g = srgbToLinear(rgb.g);
	const float b = srgbToLinear(rgb.b);

	float x = r * 0.4124564f + g * 0.3575761f + b * 0.1804375f;
	float y = r * 0.2126729f + g * 0.7151522f + b * 0.0721750f;
	float z = r * 0.0193339f + g * 0.1191920f + b * 0.9503041f;

	// D65 white point.
	x /= 0.95047f;
	z /= 1.08883f;

	const auto f = [](float t) {
		const float d = 6.f / 29.f;
		if (t > d * d * d) {
			return std::cbrt(t);
		}
		return t / (3.f * d * d) + 4.f / 29.f;
	};

	x = f(x);
	y = f(y);
	z = f(z);

	return {std::clamp(116.f * y - 16.f, 0.f, 100.f), 500.f * (x - y), 200.f * (y - z)};
}

glm::vec4 withGreyValuePercent(const glm::vec4& rgba, float targetPercent) {
	const float target = std::clamp(targetPercent, 0.f, 100.f);
	const glm::vec3 rgb{rgba.r, rgba.g, rgba.b};
	if (std::fabs(greyValuePercent(rgb) - target) < 0.01f) {
		return rgba;
	}

	// Luminance rises with value but not in step with it, because of the sRGB
	// transfer curve. Bisect instead of scaling: hue and saturation stay put, and
	// a fully saturated hue simply lands as close as its gamut allows.
	glm::vec3 hsv = rgbToHsv(rgb);
	float low = 0.f;
	float high = 1.f;
	for (int i = 0; i < 24; ++i) {
		const float mid = 0.5f * (low + high);
		hsv.z = mid;
		if (greyValuePercent(hsvToRgb(hsv)) < target) {
			low = mid;
		} else {
			high = mid;
		}
	}

	hsv.z = 0.5f * (low + high);
	const glm::vec3 out = hsvToRgb(hsv);
	return {out.r, out.g, out.b, rgba.a};
}

} // namespace color
} // namespace rigkit
