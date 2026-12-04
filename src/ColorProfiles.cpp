#include "ColorProfiles.h"

#include <cctype>
#include <filesystem>

namespace rigkit {
namespace color {
namespace {

std::string g_profilesRoot;

std::string joinUnderRoot(std::string_view relative) {
	namespace fs = std::filesystem;
	if (g_profilesRoot.empty() || relative.empty()) {
		return {};
	}
	fs::path p = fs::path(g_profilesRoot) / fs::path(std::string(relative));
	std::error_code ec;
	if (!fs::is_regular_file(p, ec)) {
		return {};
	}
	return p.lexically_normal().string();
}

} // namespace

void setProfilesRoot(std::string path) {
	g_profilesRoot = std::move(path);
}

const std::string& profilesRoot() {
	return g_profilesRoot;
}

std::string resolveWellKnownProfile(std::string_view token) {
	if (token == "srgb") {
		return joinUnderRoot("Standard_RGB/sRGB Profile.icc");
	}
	if (token == "adobe-rgb") {
		return joinUnderRoot("Standard_RGB/AdobeRGB1998.icc");
	}
	if (token == "eci-rgb-v2") {
		std::string p = joinUnderRoot("Standard_RGB/eciRGB_v2_profile/eciRGB_v2.icc");
		if (!p.empty()) {
			return p;
		}
		return joinUnderRoot("Standard_RGB/eciRGB_v2_profile/eciRGB_v2_ICCv4.icc");
	}
	if (token == "display-p3") {
		return joinUnderRoot("Standard_P3/DisplayP3.icc");
	}
	if (token == "pso-coated-v3") {
		return joinUnderRoot(
			"ECI Offset profiles (current versions)/pso-coated_v3/PSOcoated_v3.icc");
	}
	if (token == "pso-uncoated-v3") {
		return joinUnderRoot("ECI Offset profiles (current "
							 "versions)/pso-uncoated_v3_FOGRA52/PSOuncoated_v3_FOGRA52.icc");
	}
	return {};
}

std::vector<std::string> listProfiles() {
	namespace fs = std::filesystem;
	std::vector<std::string> out;
	if (g_profilesRoot.empty()) {
		return out;
	}
	std::error_code ec;
	if (!fs::is_directory(g_profilesRoot, ec)) {
		return out;
	}
	for (fs::recursive_directory_iterator it(g_profilesRoot, ec), end; it != end;
		 it.increment(ec)) {
		if (ec) {
			break;
		}
		if (!it->is_regular_file(ec)) {
			continue;
		}
		std::string ext = it->path().extension().string();
		for (char& c : ext) {
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		}
		if (ext == ".icc" || ext == ".icm") {
			out.push_back(it->path().lexically_normal().string());
		}
	}
	return out;
}

} // namespace color
} // namespace rigkit
