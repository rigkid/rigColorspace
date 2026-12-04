#pragma once

#include <entt/entt.hpp>
#include <vector>
#include "core/U_core.h"

class ColorspaceApp : public rigkit::IApp {
  public:
	ColorspaceApp() = default;
	void setup() override;
	void update(float dt) override;
	void draw() override {}

  private:
	void applySeed();

	float m_hue = 32.f;
	float m_paperY = 0.f;
	float m_paperH = 0.f;
	entt::entity m_seedChip{entt::null};
	entt::entity m_library{entt::null};
	std::vector<entt::entity> m_wheel;
	std::vector<entt::entity> m_harmony;
	std::vector<entt::entity> m_grey;
	std::vector<entt::entity> m_inkBars;
};
