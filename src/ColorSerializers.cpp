#include "ColorSerializers.h"

#include "core/TypeJson.h"
#include "ecs/AddSerializer.h"
#include "ecs/EntityIdRemap.h"
#include "CColor.h"

#include <cmath>

namespace rigkit {
namespace color {
namespace {

using project::entityIdFromString;
using project::EntityIdMap;
using project::entityIdString;
using project::ordered_json;

bool unusedCmyk(const glm::vec4& cmyk) {
	return std::fabs(cmyk.x) <= 1e-6f && std::fabs(cmyk.y) <= 1e-6f && std::fabs(cmyk.z) <= 1e-6f &&
		   std::fabs(cmyk.w) <= 1e-6f;
}

void writeSolid(ordered_json& j, const ecs::CColor& c) {
	j["rgba"] = vec4ToJson(c.rgba);
	// The CMYK quad is the print truth only for a CMYK-authored colour or a spot ink. An
	// RGB-authored colour's lane is derived (the picker syncs it), so it is not stored: the
	// colour reloads as RGB and re-derives through the document's profiles.
	const bool cmykAuthored = c.model == static_cast<int>(ecs::ColorModel::CMYK);
	if (cmykAuthored || (!c.ink.empty() && !unusedCmyk(c.cmyk))) {
		j["cmyk"] = vec4ToJson(c.cmyk);
	}
	if (!c.ink.empty()) {
		j["ink"] = c.ink;
	}
	if (c.overprintFill) {
		j["overprintFill"] = true;
	}
	if (c.overprintStroke) {
		j["overprintStroke"] = true;
	}
}

void readSolid(ecs::CColor& c, const ordered_json& j) {
	if (j.is_array()) {
		c.rgba = rgbaFromJson(j, c.rgba);
		return;
	}
	if (!j.is_object()) {
		return;
	}
	if (j.contains("rgba")) {
		c.rgba = rgbaFromJson(j["rgba"], c.rgba);
	}
	if (j.contains("cmyk")) {
		c.cmyk = vec4FromJson(j["cmyk"], c.cmyk);
		c.model = static_cast<int>(ecs::ColorModel::CMYK);
	}
	c.ink = j.value("ink", c.ink);
	c.overprintFill = j.value("overprintFill", c.overprintFill);
	c.overprintStroke = j.value("overprintStroke", c.overprintStroke);
}

void writePaintRef(ordered_json& j, entt::entity paint) {
	if (paint == entt::null) {
		j["paint"] = nullptr;
	} else {
		j["paint"] = entityIdString(paint);
	}
}

entt::entity readPaintRef(const ordered_json& j) {
	if (!j.contains("paint") || j["paint"].is_null()) {
		return entt::null;
	}
	if (j["paint"].is_string()) {
		return entityIdFromString(j["paint"].get<std::string>());
	}
	return entt::null;
}

void remapHandle(entt::entity& e, const EntityIdMap& idMap) {
	if (e == entt::null) {
		return;
	}
	const auto it = idMap.find(static_cast<std::uint32_t>(e));
	e = (it != idMap.end()) ? it->second : entt::null;
}

bool serializeColor(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CColor>(e)) {
		return false;
	}
	writeSolid(j, reg.get<ecs::CColor>(e));
	return true;
}

bool deserializeColor(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CColor c;
	if (reg.all_of<ecs::CColor>(e)) {
		c = reg.get<ecs::CColor>(e);
	}
	readSolid(c, j);
	reg.emplace_or_replace<ecs::CColor>(e, std::move(c));
	return true;
}

bool serializePaintFill(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintFill>(e)) {
		return false;
	}
	writePaintRef(j, reg.get<ecs::CPaintFill>(e).paint);
	return true;
}

bool deserializePaintFill(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintFill f;
	f.paint = readPaintRef(j);
	reg.emplace_or_replace<ecs::CPaintFill>(e, f);
	return true;
}

void remapPaintFill(entt::registry& reg, const EntityIdMap& idMap) {
	for (auto entity : reg.view<ecs::CPaintFill>()) {
		remapHandle(reg.get<ecs::CPaintFill>(entity).paint, idMap);
	}
}

bool serializePaintStroke(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintStroke>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CPaintStroke>(e);
	writePaintRef(j, s.paint);
	j["width"] = s.width;
	return true;
}

bool deserializePaintStroke(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintStroke s;
	s.paint = readPaintRef(j);
	s.width = j.value("width", s.width);
	reg.emplace_or_replace<ecs::CPaintStroke>(e, s);
	return true;
}

void remapPaintStroke(entt::registry& reg, const EntityIdMap& idMap) {
	for (auto entity : reg.view<ecs::CPaintStroke>()) {
		remapHandle(reg.get<ecs::CPaintStroke>(entity).paint, idMap);
	}
}

bool serializeSwatchLibrary(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CSwatchLibrary>(e)) {
		return false;
	}
	const auto& lib = reg.get<ecs::CSwatchLibrary>(e);
	ordered_json swatches = ordered_json::array();
	for (const auto& swatch : lib.swatches) {
		ordered_json js;
		js["name"] = swatch.name;
		ordered_json color;
		writeSolid(color, swatch.color);
		js["color"] = std::move(color);
		js["gradientIndex"] = swatch.gradientIndex;
		swatches.push_back(std::move(js));
	}
	j["swatches"] = std::move(swatches);
	j["activeFill"] = lib.activeFill;
	j["activeStroke"] = lib.activeStroke;
	return true;
}

bool deserializeSwatchLibrary(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CSwatchLibrary lib;
	if (j.contains("swatches") && j["swatches"].is_array()) {
		for (const auto& js : j["swatches"]) {
			ecs::CSwatch swatch;
			swatch.name = js.value("name", swatch.name);
			if (js.contains("color") && js["color"].is_object()) {
				readSolid(swatch.color, js["color"]);
			}
			swatch.gradientIndex = js.value("gradientIndex", swatch.gradientIndex);
			lib.swatches.push_back(std::move(swatch));
		}
	}
	lib.activeFill = j.value("activeFill", lib.activeFill);
	lib.activeStroke = j.value("activeStroke", lib.activeStroke);
	reg.emplace_or_replace<ecs::CSwatchLibrary>(e, std::move(lib));
	return true;
}

bool serializeInkSetup(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CInkSetup>(e)) {
		return false;
	}
	const auto& setup = reg.get<ecs::CInkSetup>(e);
	j["allToProcess"] = setup.allToProcess;
	ordered_json rules = ordered_json::array();
	for (const auto& rule : setup.rules) {
		ordered_json jr;
		jr["ink"] = rule.ink;
		jr["alias"] = rule.alias;
		jr["toProcess"] = rule.toProcess;
		rules.push_back(std::move(jr));
	}
	j["rules"] = std::move(rules);
	return true;
}

bool deserializeInkSetup(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CInkSetup setup;
	setup.allToProcess = j.value("allToProcess", false);
	if (j.contains("rules") && j["rules"].is_array()) {
		for (const auto& jr : j["rules"]) {
			ecs::InkRule rule;
			rule.ink = jr.value("ink", std::string());
			rule.alias = jr.value("alias", std::string());
			rule.toProcess = jr.value("toProcess", false);
			if (!rule.ink.empty()) {
				setup.rules.push_back(std::move(rule));
			}
		}
	}
	reg.emplace_or_replace<ecs::CInkSetup>(e, std::move(setup));
	return true;
}

} // namespace

void writeColorJson(ordered_json& j, const ecs::CColor& c) {
	writeSolid(j, c);
}

void readColorJson(ecs::CColor& c, const ordered_json& j) {
	readSolid(c, j);
}

void registerProjectSerializers(project::ComponentSerializerRegistry& registry) {
	project::addSerializer<ecs::CColor>(registry, "Color", "rig.paint.solid", serializeColor,
										deserializeColor);
	project::addSerializer<ecs::CPaintFill>(registry, "PaintFill", "rig.paint.fill",
											serializePaintFill, deserializePaintFill,
											remapPaintFill);
	project::addSerializer<ecs::CPaintStroke>(registry, "PaintStroke", "rig.paint.stroke",
											  serializePaintStroke, deserializePaintStroke,
											  remapPaintStroke);
	project::addSerializer<ecs::CSwatchLibrary>(registry, "SwatchLibrary",
												"x.rigkit.swatch_library", serializeSwatchLibrary,
												deserializeSwatchLibrary);
	project::addSerializer<ecs::CInkSetup>(registry, "InkSetup", "x.rigkit.ink_setup",
										   serializeInkSetup, deserializeInkSetup);
}

} // namespace color
} // namespace rigkit
