#include "ColorLut.h"

#include <algorithm>
#include <cmath>

namespace rigkit {
namespace color {
namespace {

float grid01(int i, int n) {
	return n <= 1 ? 0.f : static_cast<float>(i) / static_cast<float>(n - 1);
}

} // namespace

std::string colourLutKey(std::string_view mode, std::string_view a, std::string_view b,
						 std::string_view c, std::string_view intent) {
	std::string out;
	out.reserve(mode.size() + a.size() + b.size() + c.size() + intent.size() + 8);
	out.append(mode);
	out.push_back('|');
	out.append(a);
	out.push_back('|');
	out.append(b);
	out.push_back('|');
	out.append(c);
	out.push_back('|');
	out.append(intent);
	return out;
}

bool bakeSoftProofLutRgb8(std::vector<std::uint8_t>& rgbaOut, int& atlasW, int& atlasH,
						  const std::string& srcIccPath, const std::string& destIccPath,
						  const std::string& displayIccPath, RenderingIntent intent, int n) {
	n = std::clamp(n, 2, 33);
	atlasW = n * n;
	atlasH = n;
	const size_t voxels = static_cast<size_t>(n) * n * n;
	std::vector<std::uint8_t> rgbIn(voxels * 3);
	std::vector<std::uint8_t> rgbOut(voxels * 3);
	size_t i = 0;
	for (int b = 0; b < n; ++b) {
		for (int g = 0; g < n; ++g) {
			for (int r = 0; r < n; ++r) {
				rgbIn[i * 3 + 0] = static_cast<std::uint8_t>(grid01(r, n) * 255.f + 0.5f);
				rgbIn[i * 3 + 1] = static_cast<std::uint8_t>(grid01(g, n) * 255.f + 0.5f);
				rgbIn[i * 3 + 2] = static_cast<std::uint8_t>(grid01(b, n) * 255.f + 0.5f);
				++i;
			}
		}
	}
	if (!softProofRgb8(rgbIn.data(), voxels, rgbOut.data(), srcIccPath, destIccPath, displayIccPath,
					   intent)) {
		return false;
	}
	rgbaOut.assign(static_cast<size_t>(atlasW) * atlasH * 4, 255);
	i = 0;
	for (int b = 0; b < n; ++b) {
		for (int g = 0; g < n; ++g) {
			for (int r = 0; r < n; ++r) {
				const int x = b * n + r;
				const int y = g;
				std::uint8_t* p = rgbaOut.data() + (static_cast<size_t>(y) * atlasW + x) * 4;
				p[0] = rgbOut[i * 3 + 0];
				p[1] = rgbOut[i * 3 + 1];
				p[2] = rgbOut[i * 3 + 2];
				p[3] = 255;
				++i;
			}
		}
	}
	return true;
}

bool bakeCmykToRgbLut8(std::vector<std::uint8_t>& rgbaOut, int& atlasW, int& atlasH,
					   const std::string& cmykIccPath, const std::string& displayIccPath,
					   RenderingIntent intent, int n) {
	n = std::clamp(n, 2, 33);
	// 4D grid (C,M,Y,K) packed into an (N*N) x (N*N) 2D atlas: x = Y*N + C, y = K*N + M.
	// Default N=9 (6561 voxels) keeps interactive preview cheap; export runs full-buffer ICC.
	atlasW = n * n;
	atlasH = n * n;
	const size_t count = static_cast<size_t>(n) * n * n * n;
	std::vector<std::uint8_t> cmyk(count * 4);
	std::vector<std::uint8_t> rgb(count * 3);
	size_t idx = 0;
	for (int k = 0; k < n; ++k) {
		for (int y = 0; y < n; ++y) {
			for (int m = 0; m < n; ++m) {
				for (int c = 0; c < n; ++c) {
					cmyk[idx * 4 + 0] = static_cast<std::uint8_t>(grid01(c, n) * 255.f + 0.5f);
					cmyk[idx * 4 + 1] = static_cast<std::uint8_t>(grid01(m, n) * 255.f + 0.5f);
					cmyk[idx * 4 + 2] = static_cast<std::uint8_t>(grid01(y, n) * 255.f + 0.5f);
					cmyk[idx * 4 + 3] = static_cast<std::uint8_t>(grid01(k, n) * 255.f + 0.5f);
					++idx;
				}
			}
		}
	}
	if (!convertCmyk8ToRgb8(cmyk.data(), count, rgb.data(), cmykIccPath, displayIccPath, intent)) {
		return false;
	}
	rgbaOut.assign(static_cast<size_t>(atlasW) * atlasH * 4, 255);
	idx = 0;
	for (int k = 0; k < n; ++k) {
		for (int y = 0; y < n; ++y) {
			for (int m = 0; m < n; ++m) {
				for (int c = 0; c < n; ++c) {
					const int x = y * n + c;
					const int yy = k * n + m;
					std::uint8_t* p = rgbaOut.data() + (static_cast<size_t>(yy) * atlasW + x) * 4;
					p[0] = rgb[idx * 3 + 0];
					p[1] = rgb[idx * 3 + 1];
					p[2] = rgb[idx * 3 + 2];
					p[3] = 255;
					++idx;
				}
			}
		}
	}
	return true;
}

} // namespace color
} // namespace rigkit
