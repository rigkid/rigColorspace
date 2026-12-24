#include "ColorConverter.h"

#include "ColorConvert.h"

#include <lcms2.h>

#include <algorithm>

namespace rigkit {
namespace color {
namespace {

float cl01(float v) {
	return std::clamp(v, 0.f, 1.f);
}

cmsUInt32Number lcmsIntent(RenderingIntent intent) {
	switch (intent) {
	case RenderingIntent::Perceptual:
		return INTENT_PERCEPTUAL;
	case RenderingIntent::Saturation:
		return INTENT_SATURATION;
	case RenderingIntent::AbsoluteColorimetric:
		return INTENT_ABSOLUTE_COLORIMETRIC;
	case RenderingIntent::RelativeColorimetric:
	default:
		return INTENT_RELATIVE_COLORIMETRIC;
	}
}

} // namespace

struct ColorConverter::Impl {
	cmsHTRANSFORM toCmykXform = nullptr;
	cmsHTRANSFORM toRgbXform = nullptr;

	~Impl() {
		if (toCmykXform) {
			cmsDeleteTransform(toCmykXform);
		}
		if (toRgbXform) {
			cmsDeleteTransform(toRgbXform);
		}
	}
};

ColorConverter::ColorConverter(const std::string& rgbIccPath, const std::string& cmykIccPath,
							   RenderingIntent intent) {
	if (rgbIccPath.empty() || cmykIccPath.empty()) {
		return;
	}
	cmsHPROFILE rgb = cmsOpenProfileFromFile(rgbIccPath.c_str(), "r");
	cmsHPROFILE cmyk = cmsOpenProfileFromFile(cmykIccPath.c_str(), "r");
	if (rgb && cmyk && cmsGetColorSpace(rgb) == cmsSigRgbData &&
		cmsGetColorSpace(cmyk) == cmsSigCmykData) {
		auto impl = std::make_shared<Impl>();
		// Float CMYK in lcms2 is 0-100 (ink percent), RGB float is 0-1.
		impl->toCmykXform =
			cmsCreateTransform(rgb, TYPE_RGB_FLT, cmyk, TYPE_CMYK_FLT, lcmsIntent(intent), 0);
		impl->toRgbXform =
			cmsCreateTransform(cmyk, TYPE_CMYK_FLT, rgb, TYPE_RGB_FLT, lcmsIntent(intent), 0);
		if (impl->toCmykXform && impl->toRgbXform) {
			m_impl = std::move(impl);
		}
	}
	if (rgb) {
		cmsCloseProfile(rgb);
	}
	if (cmyk) {
		cmsCloseProfile(cmyk);
	}
}

glm::vec4 ColorConverter::toCmyk(const glm::vec3& rgb) const {
	if (!m_impl) {
		return rgbToCmyk(rgb);
	}
	const float in[3] = {cl01(rgb.r), cl01(rgb.g), cl01(rgb.b)};
	float out[4] = {0.f, 0.f, 0.f, 0.f};
	cmsDoTransform(m_impl->toCmykXform, in, out, 1);
	return {cl01(out[0] * 0.01f), cl01(out[1] * 0.01f), cl01(out[2] * 0.01f), cl01(out[3] * 0.01f)};
}

glm::vec3 ColorConverter::toRgb(const glm::vec4& cmyk) const {
	if (!m_impl) {
		return cmykToRgb(cmyk);
	}
	const float in[4] = {cl01(cmyk.x) * 100.f, cl01(cmyk.y) * 100.f, cl01(cmyk.z) * 100.f,
						 cl01(cmyk.w) * 100.f};
	float out[3] = {0.f, 0.f, 0.f};
	cmsDoTransform(m_impl->toRgbXform, in, out, 1);
	return {cl01(out[0]), cl01(out[1]), cl01(out[2])};
}

void ColorConverter::syncFromRgb(ecs::CColor& c) const {
	c.rgba.a = cl01(c.rgba.a);
	c.cmyk = toCmyk({c.rgba.r, c.rgba.g, c.rgba.b});
}

void ColorConverter::syncFromCmyk(ecs::CColor& c) const {
	c.cmyk = {cl01(c.cmyk.x), cl01(c.cmyk.y), cl01(c.cmyk.z), cl01(c.cmyk.w)};
	const glm::vec3 rgb = toRgb(c.cmyk);
	c.rgba = {rgb.r, rgb.g, rgb.b, cl01(c.rgba.a)};
}

void ColorConverter::syncBoth(ecs::CColor& c) const {
	if (c.model == static_cast<int>(ecs::ColorModel::CMYK)) {
		syncFromCmyk(c);
	} else {
		syncFromRgb(c);
	}
}

} // namespace color
} // namespace rigkit
