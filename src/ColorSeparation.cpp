#include "ColorSeparation.h"

#include <algorithm>
#include "ColorConvert.h"

namespace rigkit {
namespace color {

std::array<Ink, 4> separateCmyk(const glm::vec3& rgb, float strength) {
	return separateInks(rgbToCmyk(rgb), strength);
}

std::array<Ink, 4> separateInks(const glm::vec4& cmyk, float strength) {
	const float gain = std::max(0.1f, strength);
	const auto amount = [gain](float channel) { return std::clamp(channel * gain, 0.f, 1.f); };
	return {Ink{kProcessCyan, amount(cmyk.x)}, Ink{kProcessMagenta, amount(cmyk.y)},
			Ink{kProcessYellow, amount(cmyk.z)}, Ink{kProcessKey, amount(cmyk.w)}};
}

} // namespace color
} // namespace rigkit
