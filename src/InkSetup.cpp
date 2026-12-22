#include "InkSetup.h"

#include <algorithm>
#include <vector>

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

InkUsage inkUsage(entt::registry& reg, const std::string& ink) {
	InkUsage use;
	if (ink.empty()) {
		return use;
	}
	for (auto e : reg.view<ecs::CSwatchLibrary>()) {
		for (const auto& swatch : reg.get<ecs::CSwatchLibrary>(e).swatches) {
			use.swatches += swatch.color.ink == ink ? 1 : 0;
		}
	}
	for (auto e : reg.view<ecs::CColor>()) {
		use.objects += reg.get<ecs::CColor>(e).ink == ink ? 1 : 0;
	}
	return use;
}

int renameInk(entt::registry& reg, const std::string& from, const std::string& to) {
	if (from.empty() || to.empty() || from == to) {
		return 0;
	}
	int changed = 0;
	for (auto e : reg.view<ecs::CSwatchLibrary>()) {
		for (auto& swatch : reg.get<ecs::CSwatchLibrary>(e).swatches) {
			if (swatch.color.ink != from) {
				continue;
			}
			swatch.color.ink = to;
			if (swatch.name == from) {
				swatch.name = to;
			}
			++changed;
		}
	}
	for (auto e : reg.view<ecs::CColor>()) {
		auto& color = reg.get<ecs::CColor>(e);
		if (color.ink == from) {
			color.ink = to;
			++changed;
		}
	}
	for (auto e : reg.view<ecs::CInkSetup>()) {
		auto& setup = reg.get<ecs::CInkSetup>(e);
		for (auto& rule : setup.rules) {
			if (rule.alias == from) {
				rule.alias = to;
			}
			if (rule.ink == from) {
				rule.ink = to;
			}
		}
		// Two rules may now share a name (a merge): the first one wins.
		std::vector<ecs::InkRule> unique;
		for (auto& rule : setup.rules) {
			bool seen = false;
			for (const auto& kept : unique) {
				seen = seen || kept.ink == rule.ink;
			}
			if (!seen && rule.alias != rule.ink) {
				unique.push_back(std::move(rule));
			}
		}
		setup.rules = std::move(unique);
	}
	return changed;
}

int releaseInk(entt::registry& reg, const std::string& ink) {
	if (ink.empty() || inkUsage(reg, ink).objects > 0) {
		return -1;
	}
	int changed = 0;
	for (auto e : reg.view<ecs::CSwatchLibrary>()) {
		for (auto& swatch : reg.get<ecs::CSwatchLibrary>(e).swatches) {
			if (swatch.color.ink == ink) {
				swatch.color.ink.clear();
				++changed;
			}
		}
	}
	for (auto e : reg.view<ecs::CInkSetup>()) {
		auto& setup = reg.get<ecs::CInkSetup>(e);
		for (auto& rule : setup.rules) {
			if (rule.alias == ink) {
				rule.alias.clear();
			}
		}
		setup.rules.erase(std::remove_if(setup.rules.begin(), setup.rules.end(),
										 [&](const ecs::InkRule& r) {
											 return r.ink == ink ||
													(r.alias.empty() && !r.toProcess);
										 }),
						  setup.rules.end());
	}
	return changed;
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
