#include "ColorProfiles.h"

#include <cctype>
#include <filesystem>
#include <fstream>

namespace rigkit {
namespace color {
namespace {

std::string g_hostRoot; // the app's default tree
std::string g_userRoot; // the user's Preferences override

std::string joinUnderRoot(std::string_view relative) {
	namespace fs = std::filesystem;
	const std::string& root = profilesRoot();
	if (root.empty() || relative.empty()) {
		return {};
	}
	fs::path p = fs::path(root) / fs::path(std::string(relative));
	std::error_code ec;
	if (!fs::is_regular_file(p, ec)) {
		return {};
	}
	return p.lexically_normal().string();
}

} // namespace

void setProfilesRoot(std::string path) {
	g_hostRoot = std::move(path);
}

void setUserProfilesRoot(std::string path) {
	g_userRoot = std::move(path);
}

const std::string& profilesRoot() {
	return g_userRoot.empty() ? g_hostRoot : g_userRoot;
}

std::string resolveProfileId(std::string_view id) {
	namespace fs = std::filesystem;
	if (id.empty()) {
		return {};
	}
	if (std::string wellKnown = resolveWellKnownProfile(id); !wellKnown.empty()) {
		return wellKnown;
	}
	if (std::string underRoot = joinUnderRoot(id); !underRoot.empty()) {
		return underRoot;
	}
	std::error_code ec;
	const fs::path absolute{std::string(id)};
	if (absolute.is_absolute() && fs::is_regular_file(absolute, ec)) {
		return absolute.lexically_normal().string();
	}
	return {};
}

ProfileSpace profileSpace(const std::string& path) {
	std::ifstream in(std::filesystem::path(path), std::ios::binary);
	char header[20] = {};
	if (!in.read(header, sizeof(header))) {
		return ProfileSpace::Other;
	}
	// ICC header: bytes 16-19 are the data colour space signature.
	const std::string_view sig(header + 16, 4);
	if (sig == "RGB ") {
		return ProfileSpace::Rgb;
	}
	if (sig == "CMYK") {
		return ProfileSpace::Cmyk;
	}
	if (sig == "GRAY") {
		return ProfileSpace::Gray;
	}
	return ProfileSpace::Other;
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
	const std::string& root = profilesRoot();
	if (root.empty()) {
		return out;
	}
	std::error_code ec;
	if (!fs::is_directory(root, ec)) {
		return out;
	}
	for (fs::recursive_directory_iterator it(root, ec), end; it != end; it.increment(ec)) {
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
