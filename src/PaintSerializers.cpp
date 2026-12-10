#include "PaintSerializers.h"

#include "core/TypeJson.h"
#include "ecs/AddSerializer.h"
#include "ecs/EntityIdRemap.h"
#include "CPaintClip.h"
#include "CPaintFilter.h"
#include "CPaintFilterStep.h"
#include "CPaintLibrary.h"
#include "CPaintMarker.h"
#include "CPaintMarkers.h"
#include "CPaintMask.h"
#include "CPaintOrder.h"
#include "CPaintPattern.h"

#include <cstdint>
#include <string>
#include <vector>

namespace rigkit {
namespace color {
namespace {

using project::entityIdFromString;
using project::EntityIdMap;
using project::entityIdString;
using project::ordered_json;

void remapEntityField(entt::entity& e, const EntityIdMap& idMap) {
	if (e == entt::null) {
		return;
	}
	const auto it = idMap.find(static_cast<std::uint32_t>(e));
	e = (it != idMap.end()) ? it->second : entt::null;
}

void remapPaintClip(entt::registry& reg, const EntityIdMap& idMap) {
	for (auto entity : reg.view<ecs::CPaintClip>()) {
		remapEntityField(reg.get<ecs::CPaintClip>(entity).path, idMap);
	}
}

void remapPaintMask(entt::registry& reg, const EntityIdMap& idMap) {
	for (auto entity : reg.view<ecs::CPaintMask>()) {
		remapEntityField(reg.get<ecs::CPaintMask>(entity).source, idMap);
	}
}

void remapPaintMarkers(entt::registry& reg, const EntityIdMap& idMap) {
	for (auto entity : reg.view<ecs::CPaintMarkers>()) {
		auto& m = reg.get<ecs::CPaintMarkers>(entity);
		remapEntityField(m.start, idMap);
		remapEntityField(m.mid, idMap);
		remapEntityField(m.end, idMap);
	}
}

void remapPaintFilter(entt::registry& reg, const EntityIdMap& idMap) {
	for (auto entity : reg.view<ecs::CPaintFilter>()) {
		remapEntityField(reg.get<ecs::CPaintFilter>(entity).filter, idMap);
	}
}

void remapPaintFilterStep(entt::registry& reg, const EntityIdMap& idMap) {
	for (auto entity : reg.view<ecs::CPaintFilterStep>()) {
		remapEntityField(reg.get<ecs::CPaintFilterStep>(entity).asset, idMap);
	}
}

bool serializeEntityRef(ordered_json& j, const char* key, entt::entity e) {
	if (e == entt::null) {
		return false;
	}
	j[key] = entityIdString(e);
	return true;
}

entt::entity readEntityRef(const ordered_json& j, const char* key) {
	if (!j.contains(key) || !j[key].is_string()) {
		return entt::null;
	}
	return entityIdFromString(j[key].get<std::string>());
}

bool serializePaintClip(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintClip>(e)) {
		return false;
	}
	return serializeEntityRef(j, "path", reg.get<ecs::CPaintClip>(e).path);
}

bool deserializePaintClip(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintClip c;
	c.path = readEntityRef(j, "path");
	reg.emplace_or_replace<ecs::CPaintClip>(e, c);
	return true;
}

bool serializePaintMask(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintMask>(e)) {
		return false;
	}
	const auto& m = reg.get<ecs::CPaintMask>(e);
	if (m.source == entt::null) {
		return false;
	}
	j["source"] = entityIdString(m.source);
	if (m.channel == ecs::CPaintMask::Channel::Alpha) {
		j["channel"] = "alpha";
	}
	return true;
}

bool deserializePaintMask(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintMask m;
	m.source = readEntityRef(j, "source");
	m.channel = j.value("channel", std::string("luminance")) == "alpha"
					? ecs::CPaintMask::Channel::Alpha
					: ecs::CPaintMask::Channel::Luminance;
	reg.emplace_or_replace<ecs::CPaintMask>(e, m);
	return true;
}

bool serializePaintMarkers(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintMarkers>(e)) {
		return false;
	}
	const auto& m = reg.get<ecs::CPaintMarkers>(e);
	bool any = false;
	any = serializeEntityRef(j, "start", m.start) || any;
	any = serializeEntityRef(j, "mid", m.mid) || any;
	any = serializeEntityRef(j, "end", m.end) || any;
	return any;
}

bool deserializePaintMarkers(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintMarkers m;
	m.start = readEntityRef(j, "start");
	m.mid = readEntityRef(j, "mid");
	m.end = readEntityRef(j, "end");
	reg.emplace_or_replace<ecs::CPaintMarkers>(e, m);
	return true;
}

bool serializePaintMarker(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintMarker>(e)) {
		return false;
	}
	const auto& m = reg.get<ecs::CPaintMarker>(e);
	j["width"] = m.width;
	j["height"] = m.height;
	if (m.ref.x != 0.f || m.ref.y != 0.f) {
		j["ref"] = vec2ToJson(m.ref);
	}
	if (m.orient == ecs::CPaintMarker::Orient::AutoStartReverse) {
		j["orient"] = "auto-start-reverse";
	} else if (m.orient == ecs::CPaintMarker::Orient::Angle) {
		j["orient"] = "angle";
		j["orientDegrees"] = m.orientDegrees;
	}
	if (m.units == ecs::CPaintMarker::Units::UserSpace) {
		j["units"] = "user-space";
	}
	return true;
}

bool deserializePaintMarker(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintMarker m;
	m.width = j.value("width", m.width);
	m.height = j.value("height", m.height);
	if (j.contains("ref")) {
		m.ref = vec2FromJson(j["ref"], m.ref);
	}
	const std::string o = j.value("orient", std::string("auto"));
	m.orient = o == "auto-start-reverse" ? ecs::CPaintMarker::Orient::AutoStartReverse
			   : o == "angle"			 ? ecs::CPaintMarker::Orient::Angle
										 : ecs::CPaintMarker::Orient::Auto;
	m.orientDegrees = j.value("orientDegrees", m.orientDegrees);
	m.units = j.value("units", std::string("stroke-width")) == "user-space"
				  ? ecs::CPaintMarker::Units::UserSpace
				  : ecs::CPaintMarker::Units::StrokeWidth;
	reg.emplace_or_replace<ecs::CPaintMarker>(e, m);
	return true;
}

bool serializePaintPattern(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintPattern>(e)) {
		return false;
	}
	const auto& p = reg.get<ecs::CPaintPattern>(e);
	j["width"] = p.width;
	j["height"] = p.height;
	if (p.units == ecs::CPaintPattern::Units::UserSpace) {
		j["units"] = "user-space";
	}
	if (p.contentUnits == ecs::CPaintPattern::Units::Object) {
		j["contentUnits"] = "object";
	}
	return true;
}

bool deserializePaintPattern(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintPattern p;
	p.width = j.value("width", p.width);
	p.height = j.value("height", p.height);
	p.units = j.value("units", std::string("object")) == "user-space"
				  ? ecs::CPaintPattern::Units::UserSpace
				  : ecs::CPaintPattern::Units::Object;
	p.contentUnits = j.value("contentUnits", std::string("user-space")) == "object"
						 ? ecs::CPaintPattern::Units::Object
						 : ecs::CPaintPattern::Units::UserSpace;
	reg.emplace_or_replace<ecs::CPaintPattern>(e, p);
	return true;
}

bool serializePaintOrder(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintOrder>(e)) {
		return false;
	}
	const auto& o = reg.get<ecs::CPaintOrder>(e);
	if (o.layers.empty()) {
		return false;
	}
	auto layers = ordered_json::array();
	for (auto layer : o.layers) {
		layers.push_back(layer == ecs::CPaintOrder::Layer::Stroke	 ? "stroke"
						 : layer == ecs::CPaintOrder::Layer::Markers ? "markers"
																	 : "fill");
	}
	j["layers"] = std::move(layers);
	return true;
}

bool deserializePaintOrder(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintOrder o;
	if (j.contains("layers") && j["layers"].is_array()) {
		for (const auto& layer : j["layers"]) {
			const std::string s = layer.get<std::string>();
			o.layers.push_back(s == "stroke"	? ecs::CPaintOrder::Layer::Stroke
							   : s == "markers" ? ecs::CPaintOrder::Layer::Markers
												: ecs::CPaintOrder::Layer::Fill);
		}
	}
	reg.emplace_or_replace<ecs::CPaintOrder>(e, std::move(o));
	return true;
}

bool serializePaintFilter(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintFilter>(e)) {
		return false;
	}
	const auto& f = reg.get<ecs::CPaintFilter>(e);
	bool any = serializeEntityRef(j, "filter", f.filter);
	if (f.primitiveUnits == ecs::CPaintFilter::Units::Object) {
		j["primitiveUnits"] = "object";
		any = true;
	}
	return any;
}

bool deserializePaintFilter(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintFilter f;
	f.filter = readEntityRef(j, "filter");
	f.primitiveUnits = j.value("primitiveUnits", std::string("user-space")) == "object"
						   ? ecs::CPaintFilter::Units::Object
						   : ecs::CPaintFilter::Units::UserSpace;
	reg.emplace_or_replace<ecs::CPaintFilter>(e, f);
	return true;
}

const char* filterKindName(ecs::CPaintFilterStep::Kind k) {
	switch (k) {
	case ecs::CPaintFilterStep::Kind::Blend:
		return "blend";
	case ecs::CPaintFilterStep::Kind::ColorMatrix:
		return "color-matrix";
	case ecs::CPaintFilterStep::Kind::ComponentTransfer:
		return "component-transfer";
	case ecs::CPaintFilterStep::Kind::Composite:
		return "composite";
	case ecs::CPaintFilterStep::Kind::Convolve:
		return "convolve";
	case ecs::CPaintFilterStep::Kind::DiffuseLight:
		return "diffuse-light";
	case ecs::CPaintFilterStep::Kind::Displacement:
		return "displacement";
	case ecs::CPaintFilterStep::Kind::DropShadow:
		return "drop-shadow";
	case ecs::CPaintFilterStep::Kind::Flood:
		return "flood";
	case ecs::CPaintFilterStep::Kind::Blur:
		return "blur";
	case ecs::CPaintFilterStep::Kind::Image:
		return "image";
	case ecs::CPaintFilterStep::Kind::Merge:
		return "merge";
	case ecs::CPaintFilterStep::Kind::Morphology:
		return "morphology";
	case ecs::CPaintFilterStep::Kind::Offset:
		return "offset";
	case ecs::CPaintFilterStep::Kind::SpecularLight:
		return "specular-light";
	case ecs::CPaintFilterStep::Kind::Tile:
		return "tile";
	case ecs::CPaintFilterStep::Kind::Turbulence:
		return "turbulence";
	}
	return "blur";
}

ecs::CPaintFilterStep::Kind filterKindFromName(const std::string& s) {
	if (s == "blend") {
		return ecs::CPaintFilterStep::Kind::Blend;
	}
	if (s == "color-matrix") {
		return ecs::CPaintFilterStep::Kind::ColorMatrix;
	}
	if (s == "component-transfer") {
		return ecs::CPaintFilterStep::Kind::ComponentTransfer;
	}
	if (s == "composite") {
		return ecs::CPaintFilterStep::Kind::Composite;
	}
	if (s == "convolve") {
		return ecs::CPaintFilterStep::Kind::Convolve;
	}
	if (s == "diffuse-light") {
		return ecs::CPaintFilterStep::Kind::DiffuseLight;
	}
	if (s == "displacement") {
		return ecs::CPaintFilterStep::Kind::Displacement;
	}
	if (s == "drop-shadow") {
		return ecs::CPaintFilterStep::Kind::DropShadow;
	}
	if (s == "flood") {
		return ecs::CPaintFilterStep::Kind::Flood;
	}
	if (s == "image") {
		return ecs::CPaintFilterStep::Kind::Image;
	}
	if (s == "merge") {
		return ecs::CPaintFilterStep::Kind::Merge;
	}
	if (s == "morphology") {
		return ecs::CPaintFilterStep::Kind::Morphology;
	}
	if (s == "offset") {
		return ecs::CPaintFilterStep::Kind::Offset;
	}
	if (s == "specular-light") {
		return ecs::CPaintFilterStep::Kind::SpecularLight;
	}
	if (s == "tile") {
		return ecs::CPaintFilterStep::Kind::Tile;
	}
	if (s == "turbulence") {
		return ecs::CPaintFilterStep::Kind::Turbulence;
	}
	return ecs::CPaintFilterStep::Kind::Blur;
}

bool serializePaintFilterStep(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintFilterStep>(e)) {
		return false;
	}
	const auto& s = reg.get<ecs::CPaintFilterStep>(e);
	j["kind"] = filterKindName(s.kind);
	if (!s.in.empty()) {
		j["in"] = s.in;
	}
	if (!s.in2.empty()) {
		j["in2"] = s.in2;
	}
	if (s.stdDeviation != 0.f) {
		j["stdDeviation"] = s.stdDeviation;
	}
	if (s.offset.x != 0.f || s.offset.y != 0.f) {
		j["offset"] = vec2ToJson(s.offset);
	}
	if (!s.values.empty()) {
		j["values"] = s.values;
	}
	if (s.kind == ecs::CPaintFilterStep::Kind::Composite ||
		s.kind == ecs::CPaintFilterStep::Kind::Morphology) {
		const char* op = "over";
		switch (s.op) {
		case ecs::CPaintFilterStep::Operator::In:
			op = "in";
			break;
		case ecs::CPaintFilterStep::Operator::Out:
			op = "out";
			break;
		case ecs::CPaintFilterStep::Operator::Atop:
			op = "atop";
			break;
		case ecs::CPaintFilterStep::Operator::Xor:
			op = "xor";
			break;
		case ecs::CPaintFilterStep::Operator::Arithmetic:
			op = "arithmetic";
			break;
		case ecs::CPaintFilterStep::Operator::Erode:
			op = "erode";
			break;
		case ecs::CPaintFilterStep::Operator::Dilate:
			op = "dilate";
			break;
		default:
			break;
		}
		j["operator"] = op;
	}
	if (s.radius != 0.f) {
		j["radius"] = s.radius;
	}
	if (s.kind == ecs::CPaintFilterStep::Kind::Flood) {
		j["rgba"] = colorToJson(s.rgba);
	}
	serializeEntityRef(j, "asset", s.asset);
	return true;
}

bool deserializePaintFilterStep(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintFilterStep s;
	s.kind = filterKindFromName(j.value("kind", std::string("blur")));
	s.in = j.value("in", s.in);
	s.in2 = j.value("in2", s.in2);
	s.stdDeviation = j.value("stdDeviation", s.stdDeviation);
	if (j.contains("offset")) {
		s.offset = vec2FromJson(j["offset"], s.offset);
	}
	if (j.contains("values") && j["values"].is_array()) {
		s.values = j["values"].get<std::vector<float>>();
	}
	const std::string op = j.value("operator", std::string("over"));
	s.op = op == "in"			? ecs::CPaintFilterStep::Operator::In
		   : op == "out"		? ecs::CPaintFilterStep::Operator::Out
		   : op == "atop"		? ecs::CPaintFilterStep::Operator::Atop
		   : op == "xor"		? ecs::CPaintFilterStep::Operator::Xor
		   : op == "arithmetic" ? ecs::CPaintFilterStep::Operator::Arithmetic
		   : op == "erode"		? ecs::CPaintFilterStep::Operator::Erode
		   : op == "dilate"		? ecs::CPaintFilterStep::Operator::Dilate
								: ecs::CPaintFilterStep::Operator::Over;
	s.radius = j.value("radius", s.radius);
	if (j.contains("rgba")) {
		s.rgba = rgbaFromJson(j["rgba"], s.rgba);
	}
	s.asset = readEntityRef(j, "asset");
	reg.emplace_or_replace<ecs::CPaintFilterStep>(e, std::move(s));
	return true;
}

ordered_json gradientToJson(const ecs::CGradient& g) {
	ordered_json j;
	j["name"] = g.name;
	j["kind"] = g.kind == ecs::CGradient::Kind::Radial ? "radial" : "linear";
	j["interp"] = static_cast<int>(g.interp);
	j["spread"] = static_cast<int>(g.spread);
	j["angle"] = g.angle;
	j["center"] = vec2ToJson(g.center);
	j["innerRadius"] = g.innerRadius;
	j["outerRadius"] = g.outerRadius;
	ordered_json stops = ordered_json::array();
	for (const auto& s : g.stops) {
		stops.push_back({{"t", s.t}, {"rgba", vec4ToJson(s.rgba)}, {"intensity", s.intensity}});
	}
	j["stops"] = std::move(stops);
	return j;
}

ecs::CGradient gradientFromJson(const ordered_json& j) {
	ecs::CGradient g;
	g.name = j.value("name", g.name);
	if (j.contains("kind") && j["kind"].is_string()) {
		g.kind = j["kind"].get<std::string>() == "radial" ? ecs::CGradient::Kind::Radial
														  : ecs::CGradient::Kind::Linear;
	}
	g.interp = static_cast<ecs::CGradient::Interp>(j.value("interp", static_cast<int>(g.interp)));
	g.spread = static_cast<ecs::CGradient::Spread>(j.value("spread", static_cast<int>(g.spread)));
	g.angle = j.value("angle", g.angle);
	if (j.contains("center")) {
		g.center = vec2FromJson(j["center"], g.center);
	}
	g.innerRadius = j.value("innerRadius", g.innerRadius);
	g.outerRadius = j.value("outerRadius", g.outerRadius);
	if (j.contains("stops") && j["stops"].is_array()) {
		for (const auto& s : j["stops"]) {
			ecs::CGradientStop stop;
			stop.t = s.value("t", s.value("position", 0.f));
			if (s.contains("rgba")) {
				stop.rgba = vec4FromJson(s["rgba"]);
			} else if (s.contains("color")) {
				stop.rgba = vec4FromJson(s["color"]);
			}
			stop.intensity = s.value("intensity", 1.f);
			g.stops.push_back(stop);
		}
	}
	return g;
}

bool serializePaintLibrary(entt::registry& reg, entt::entity e, ordered_json& j) {
	if (!reg.all_of<ecs::CPaintLibrary>(e)) {
		return false;
	}
	const auto& lib = reg.get<ecs::CPaintLibrary>(e);
	ordered_json grads = ordered_json::array();
	for (const auto& g : lib.gradients) {
		grads.push_back(gradientToJson(g));
	}
	j["gradients"] = std::move(grads);
	return true;
}

bool deserializePaintLibrary(entt::registry& reg, entt::entity e, const ordered_json& j) {
	ecs::CPaintLibrary lib;
	if (j.contains("gradients") && j["gradients"].is_array()) {
		for (const auto& g : j["gradients"]) {
			lib.gradients.push_back(gradientFromJson(g));
		}
	}
	reg.emplace_or_replace<ecs::CPaintLibrary>(e, std::move(lib));
	return true;
}

} // namespace

void registerPaintSerializers(project::ComponentSerializerRegistry& registry) {
	using project::addSerializer;

	addSerializer<ecs::CPaintClip>(registry, "PaintClip", "rig.paint.clip", serializePaintClip,
								   deserializePaintClip, remapPaintClip);
	addSerializer<ecs::CPaintMask>(registry, "PaintMask", "rig.paint.mask", serializePaintMask,
								   deserializePaintMask, remapPaintMask);
	addSerializer<ecs::CPaintMarkers>(registry, "PaintMarkers", "rig.paint.markers",
									  serializePaintMarkers, deserializePaintMarkers,
									  remapPaintMarkers);
	addSerializer<ecs::CPaintMarker>(registry, "PaintMarker", "rig.paint.marker",
									 serializePaintMarker, deserializePaintMarker);
	addSerializer<ecs::CPaintPattern>(registry, "PaintPattern", "rig.paint.pattern",
									  serializePaintPattern, deserializePaintPattern);
	addSerializer<ecs::CPaintOrder>(registry, "PaintOrder", "rig.paint.order", serializePaintOrder,
									deserializePaintOrder);
	addSerializer<ecs::CPaintFilter>(registry, "PaintFilter", "rig.paint.filter",
									 serializePaintFilter, deserializePaintFilter,
									 remapPaintFilter);
	addSerializer<ecs::CPaintFilterStep>(registry, "PaintFilterStep", "rig.paint.filter_step",
										 serializePaintFilterStep, deserializePaintFilterStep,
										 remapPaintFilterStep);
	addSerializer<ecs::CPaintLibrary>(registry, "PaintLibrary", "x.rigkit.paint_library",
									  serializePaintLibrary, deserializePaintLibrary);
}

} // namespace color
} // namespace rigkit
