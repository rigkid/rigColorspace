#include "ColorIcc.h"

#include "ColorConvert.h"

#include <lcms2.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace rigkit {
namespace color {
namespace {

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

struct TransformGuard {
	cmsHTRANSFORM xform = nullptr;
	~TransformGuard() {
		if (xform) {
			cmsDeleteTransform(xform);
		}
	}
};

cmsHTRANSFORM openRgbToCmyk(const std::string& srcIccPath, const std::string& dstIccPath,
							RenderingIntent intent) {
	if (srcIccPath.empty() || dstIccPath.empty()) {
		return nullptr;
	}
	cmsHPROFILE src = cmsOpenProfileFromFile(srcIccPath.c_str(), "r");
	cmsHPROFILE dst = cmsOpenProfileFromFile(dstIccPath.c_str(), "r");
	if (!src || !dst) {
		if (src) {
			cmsCloseProfile(src);
		}
		if (dst) {
			cmsCloseProfile(dst);
		}
		return nullptr;
	}
	cmsHTRANSFORM xform =
		cmsCreateTransform(src, TYPE_RGB_FLT, dst, TYPE_CMYK_FLT, lcmsIntent(intent), 0);
	cmsCloseProfile(src);
	cmsCloseProfile(dst);
	return xform;
}

} // namespace

RenderingIntent parseRenderingIntent(std::string_view literal) {
	if (literal == "perceptual") {
		return RenderingIntent::Perceptual;
	}
	if (literal == "saturation") {
		return RenderingIntent::Saturation;
	}
	if (literal == "absolute-colorimetric") {
		return RenderingIntent::AbsoluteColorimetric;
	}
	return RenderingIntent::RelativeColorimetric;
}

const char* renderingIntentLiteral(RenderingIntent intent) {
	switch (intent) {
	case RenderingIntent::Perceptual:
		return "perceptual";
	case RenderingIntent::Saturation:
		return "saturation";
	case RenderingIntent::AbsoluteColorimetric:
		return "absolute-colorimetric";
	case RenderingIntent::RelativeColorimetric:
	default:
		return "relative-colorimetric";
	}
}

glm::vec4 rgbToCmykIcc(const glm::vec3& rgb, const std::string& srcIccPath,
					   const std::string& dstIccPath, RenderingIntent intent) {
	TransformGuard guard;
	guard.xform = openRgbToCmyk(srcIccPath, dstIccPath, intent);
	if (!guard.xform) {
		return rgbToCmyk(rgb);
	}
	float in[3] = {std::clamp(rgb.r, 0.f, 1.f), std::clamp(rgb.g, 0.f, 1.f),
				   std::clamp(rgb.b, 0.f, 1.f)};
	float out[4] = {0.f, 0.f, 0.f, 0.f};
	cmsDoTransform(guard.xform, in, out, 1);
	// lcms2 float CMYK is always 0-100 ink percent. Guessing the scale from the
	// values misread near-white tints (all channels under 1%) as 0-1 fractions.
	return {std::clamp(out[0] * 0.01f, 0.f, 1.f), std::clamp(out[1] * 0.01f, 0.f, 1.f),
			std::clamp(out[2] * 0.01f, 0.f, 1.f), std::clamp(out[3] * 0.01f, 0.f, 1.f)};
}

bool convertRgb8ToCmyk8(const std::uint8_t* rgb, std::size_t pixelCount, std::uint8_t* cmykOut,
						const std::string& srcIccPath, const std::string& dstIccPath,
						RenderingIntent intent) {
	if (!rgb || !cmykOut || pixelCount == 0) {
		return false;
	}
	if (srcIccPath.empty() || dstIccPath.empty()) {
		return false;
	}
	cmsHPROFILE src = cmsOpenProfileFromFile(srcIccPath.c_str(), "r");
	cmsHPROFILE dst = cmsOpenProfileFromFile(dstIccPath.c_str(), "r");
	if (!src || !dst) {
		if (src) {
			cmsCloseProfile(src);
		}
		if (dst) {
			cmsCloseProfile(dst);
		}
		return false;
	}
	cmsHTRANSFORM xform =
		cmsCreateTransform(src, TYPE_RGB_8, dst, TYPE_CMYK_8, lcmsIntent(intent), 0);
	cmsCloseProfile(src);
	cmsCloseProfile(dst);
	if (!xform) {
		return false;
	}
	cmsDoTransform(xform, rgb, cmykOut, static_cast<cmsUInt32Number>(pixelCount));
	cmsDeleteTransform(xform);
	return true;
}

bool convertCmyk8ToRgb8(const std::uint8_t* cmyk, std::size_t pixelCount, std::uint8_t* rgbOut,
						const std::string& srcIccPath, const std::string& dstIccPath,
						RenderingIntent intent) {
	if (!cmyk || !rgbOut || pixelCount == 0 || srcIccPath.empty() || dstIccPath.empty()) {
		return false;
	}
	cmsHPROFILE src = cmsOpenProfileFromFile(srcIccPath.c_str(), "r");
	cmsHPROFILE dst = cmsOpenProfileFromFile(dstIccPath.c_str(), "r");
	if (!src || !dst) {
		if (src) {
			cmsCloseProfile(src);
		}
		if (dst) {
			cmsCloseProfile(dst);
		}
		return false;
	}
	cmsHTRANSFORM xform =
		cmsCreateTransform(src, TYPE_CMYK_8, dst, TYPE_RGB_8, lcmsIntent(intent), 0);
	cmsCloseProfile(src);
	cmsCloseProfile(dst);
	if (!xform) {
		return false;
	}
	cmsDoTransform(xform, cmyk, rgbOut, static_cast<cmsUInt32Number>(pixelCount));
	cmsDeleteTransform(xform);
	return true;
}

bool softProofRgb8(const std::uint8_t* rgbIn, std::size_t pixelCount, std::uint8_t* rgbOut,
				   const std::string& srcIccPath, const std::string& destIccPath,
				   const std::string& displayIccPath, RenderingIntent intent) {
	if (!rgbIn || !rgbOut || pixelCount == 0 || srcIccPath.empty() || destIccPath.empty()) {
		return false;
	}
	std::vector<std::uint8_t> cmyk(pixelCount * 4);
	if (!convertRgb8ToCmyk8(rgbIn, pixelCount, cmyk.data(), srcIccPath, destIccPath, intent)) {
		return false;
	}
	const std::string& display = displayIccPath.empty() ? srcIccPath : displayIccPath;
	return convertCmyk8ToRgb8(cmyk.data(), pixelCount, rgbOut, destIccPath, display, intent);
}

bool isRgbInDestGamut(const glm::vec3& rgb, const std::string& srcIccPath,
					  const std::string& dstIccPath, RenderingIntent intent, float epsilon) {
	if (srcIccPath.empty() || dstIccPath.empty()) {
		return true;
	}
	const glm::vec4 cmyk = rgbToCmykIcc(rgb, srcIccPath, dstIccPath, intent);
	std::uint8_t c8[4] = {static_cast<std::uint8_t>(std::clamp(cmyk.x, 0.f, 1.f) * 255.f + 0.5f),
						  static_cast<std::uint8_t>(std::clamp(cmyk.y, 0.f, 1.f) * 255.f + 0.5f),
						  static_cast<std::uint8_t>(std::clamp(cmyk.z, 0.f, 1.f) * 255.f + 0.5f),
						  static_cast<std::uint8_t>(std::clamp(cmyk.w, 0.f, 1.f) * 255.f + 0.5f)};
	std::uint8_t r8[3] = {0, 0, 0};
	if (!convertCmyk8ToRgb8(c8, 1, r8, dstIccPath, srcIccPath, intent)) {
		return true;
	}
	const float rr = static_cast<float>(r8[0]) / 255.f;
	const float gg = static_cast<float>(r8[1]) / 255.f;
	const float bb = static_cast<float>(r8[2]) / 255.f;
	return std::abs(rr - rgb.r) <= epsilon && std::abs(gg - rgb.g) <= epsilon &&
		   std::abs(bb - rgb.b) <= epsilon;
}

} // namespace color
} // namespace rigkit
