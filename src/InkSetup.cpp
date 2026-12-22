#include "InkSetup.h"

namespace rigkit {
namespace color {

InkTarget resolveInk(const ecs::CInkSetup* setup, const std::string& ink) {
	InkTarget out;
	if (ink.empty()) {
		return out;
	}
	if (!setup || setup->empty()) {
		out.spot = true;
		out.ink = ink;
		return out;
	}
	std::string current = ink;
	for (int hop = 0; hop < 8; ++hop) {
		const ecs::InkRule* rule = setup->find(current);
		if (setup->allToProcess || (rule && rule->toProcess)) {
			return out; // process
		}
		if (!rule || rule->alias.empty() || rule->alias == current) {
			break;
		}
		current = rule->alias;
	}
	out.spot = true;
	out.ink = current;
	return out;
}

const ecs::CInkSetup* findInkSetup(entt::registry& reg) {
	for (auto e : reg.view<ecs::CInkSetup>()) {
		return &reg.get<ecs::CInkSetup>(e);
	}
	return nullptr;
}

ecs::CInkSetup& ensureInkSetup(entt::registry& reg, entt::entity owner) {
	for (auto e : reg.view<ecs::CInkSetup>()) {
		return reg.get<ecs::CInkSetup>(e);
	}
	return reg.emplace<ecs::CInkSetup>(owner);
}

} // namespace color
} // namespace rigkit
