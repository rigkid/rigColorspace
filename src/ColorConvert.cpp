#include "ColorConvert.h"

#include <algorithm>
#include <cmath>

namespace rigkit {
namespace color {
namespace {

float cl01(float v) {
	return std::clamp(v, 0.f, 1.f);
}

} // namespace

glm::vec4 rgbToCmyk(const glm::vec3& rgb) {
	const float r = cl01(rgb.r);
	const float g = cl01(rgb.g);
	const float b = cl01(rgb.b);
	const float k = 1.f - std::max(r, std::max(g, b));
	if (k >= 1.f - 1e-6f) {
		return {0.f, 0.f, 0.f, 1.f};
	}
	const float denom = 1.f - k;
	return {(1.f - r - k) / denom, (1.f - g - k) / denom, (1.f - b - k) / denom, k};
}

glm::vec3 cmykToRgb(const glm::vec4& cmyk) {
	const float c = cl01(cmyk.x);
	const float m = cl01(cmyk.y);
	const float y = cl01(cmyk.z);
	const float k = cl01(cmyk.w);
	return {cl01((1.f - c) * (1.f - k)), cl01((1.f - m) * (1.f - k)), cl01((1.f - y) * (1.f - k))};
}

glm::vec3 rgbToHsv(const glm::vec3& rgb) {
	const float r = cl01(rgb.r);
	const float g = cl01(rgb.g);
	const float b = cl01(rgb.b);
	const float maxC = std::max(r, std::max(g, b));
	const float minC = std::min(r, std::min(g, b));
	const float span = maxC - minC;

	float hue = 0.f;
	if (span > 1e-6f) {
		if (maxC == r) {
			hue = 60.f * std::fmod((g - b) / span, 6.f);
		} else if (maxC == g) {
			hue = 60.f * ((b - r) / span + 2.f);
		} else {
			hue = 60.f * ((r - g) / span + 4.f);
		}
	}
	if (hue < 0.f) {
		hue += 360.f;
	}
	const float sat = maxC <= 1e-6f ? 0.f : span / maxC;
	return {hue, sat, maxC};
}

glm::vec3 hsvToRgb(const glm::vec3& hsv) {
	const float sat = cl01(hsv.y);
	const float val = cl01(hsv.z);
	if (sat <= 1e-6f) {
		return {val, val, val};
	}

	float hue = std::fmod(hsv.x, 360.f);
	if (hue < 0.f) {
		hue += 360.f;
	}
	const float sector = hue / 60.f;
	const int index = static_cast<int>(sector) % 6;
	const float frac = sector - std::floor(sector);
	const float p = val * (1.f - sat);
	const float q = val * (1.f - sat * frac);
	const float t = val * (1.f - sat * (1.f - frac));

	switch (index) {
	case 0:
		return {val, t, p};
	case 1:
		return {q, val, p};
	case 2:
		return {p, val, t};
	case 3:
		return {p, q, val};
	case 4:
		return {t, p, val};
	default:
		return {val, p, q};
	}
}

void syncFromRgb(ecs::CColor& c) {
	c.rgba.r = cl01(c.rgba.r);
	c.rgba.g = cl01(c.rgba.g);
	c.rgba.b = cl01(c.rgba.b);
	c.rgba.a = cl01(c.rgba.a);
	c.cmyk = rgbToCmyk({c.rgba.r, c.rgba.g, c.rgba.b});
}

void syncFromCmyk(ecs::CColor& c) {
	c.cmyk.x = cl01(c.cmyk.x);
	c.cmyk.y = cl01(c.cmyk.y);
	c.cmyk.z = cl01(c.cmyk.z);
	c.cmyk.w = cl01(c.cmyk.w);
	const glm::vec3 rgb = cmykToRgb(c.cmyk);
	c.rgba.r = rgb.r;
	c.rgba.g = rgb.g;
	c.rgba.b = rgb.b;
	c.rgba.a = cl01(c.rgba.a);
}

void syncBoth(ecs::CColor& c) {
	if (c.model == static_cast<int>(ecs::ColorModel::CMYK)) {
		syncFromCmyk(c);
	} else {
		syncFromRgb(c);
	}
}

} // namespace color
} // namespace rigkit
