#include "app.h"

#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "packs/rigColorspace/src/CColor.h"
#include "packs/rigColorspace/src/ColorConvert.h"
#include "packs/rigColorspace/src/ColorHarmony.h"
#include "packs/rigColorspace/src/ColorSeparation.h"
#include "packs/rigColorspace/src/ColorTheory.h"
#include "packs/rigColorspace/src/rigColorspace.h"
#include "packs/rigComponent/src/CDrawStyle.h"
#include "packs/rigComponent/src/CRectangle.h"
#include "packs/rigComponent/src/CTransform.h"
#include "packs/rigComponent/src/rig.h"
#include "packs/rigComponent/src/rigComponent.h"
#include "packs/rigProject/src/rigProject.h"
#include "packs/rigSystems/src/rigSystems.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace {

constexpr int kWheel = 12;
constexpr float kHueSpeed = 18.f;

rigkit::ecs::CDrawStyle solid(const glm::vec4& c) {
	return rig::fill(c.r, c.g, c.b, c.a);
}

void paint(rigkit::MEcs& ecs, entt::entity e, const glm::vec4& c) {
	auto& style = ecs.getComponent<rigkit::ecs::CDrawStyle>(e);
	style.setFillColor(c.r, c.g, c.b, c.a);
}

rigkit::ecs::CColor makeSeed(float hue) {
	rigkit::ecs::CColor seed;
	seed.model = static_cast<int>(rigkit::ecs::ColorModel::RGB);
	const glm::vec3 rgb = rigkit::color::hsvToRgb({hue, 0.82f, 0.96f});
	seed.rgba = {rgb.r, rgb.g, rgb.b, 1.f};
	rigkit::color::syncFromRgb(seed);
	return seed;
}

constexpr rigkit::color::Harmony kHarmonies[] = {
	rigkit::color::Harmony::Complementary, rigkit::color::Harmony::Triadic,
	rigkit::color::Harmony::Analogous,	   rigkit::color::Harmony::SplitComplementary,
	rigkit::color::Harmony::Tetradic,	   rigkit::color::Harmony::Monochromatic,
};

rigkit::ecs::CSwatchLibrary bookFrom(const rigkit::ecs::CColor& seed) {
	rigkit::ecs::CSwatchLibrary lib;
	rigkit::ecs::CSwatch swatch;
	swatch.name = "Seed";
	swatch.color = seed;
	lib.swatches.push_back(std::move(swatch));
	lib.activeFill = 0;
	for (auto harmony : kHarmonies) {
		rigkit::color::appendHarmony(lib, 0, harmony);
	}
	return lib;
}

std::vector<glm::vec4> chipColors(const glm::vec4& seed) {
	std::vector<glm::vec4> out;
	out.push_back(seed);
	for (auto harmony : kHarmonies) {
		const auto more = rigkit::color::harmonyOf(seed, harmony);
		out.insert(out.end(), more.begin(), more.end());
	}
	return out;
}

void placeRect(rigkit::MEcs& ecs, entt::entity e, float x, float y, float w, float h) {
	auto& xf = ecs.getComponent<rigkit::ecs::CTransform>(e);
	auto& rect = ecs.getComponent<rigkit::ecs::CRectangle>(e);
	xf.position.x = x;
	xf.position.y = y;
	rect.width = w;
	rect.height = h;
}

int presentWidth(rigkit::RigKitEngine& engine, int fallback) {
	int dw = 0, dh = 0, fw = 0, fh = 0;
	engine.getPresentSize(dw, dh, fw, fh);
	(void)dh;
	(void)fw;
	(void)fh;
	return dw > 80 ? dw : fallback;
}

int presentHeight(rigkit::RigKitEngine& engine, int fallback) {
	int dw = 0, dh = 0, fw = 0, fh = 0;
	engine.getPresentSize(dw, dh, fw, fh);
	(void)dw;
	(void)fw;
	(void)fh;
	return dh > 80 ? dh : fallback;
}

} // namespace

void ColorspaceApp::setup() {
	m_engine->setClearColor(0.08f, 0.08f, 0.10f, 1.0f);

	auto* packs = m_engine->getPackManager();
	if (!packs) {
		return;
	}
	packs->registerPack<rigkit::rigComponent>();
	packs->registerPack<rigkit::rigProject>();
	packs->registerPack<rigkit::rigColorspace>();
	packs->registerPack<rigkit::rigSystems>();
	packs->initAll();
	packs->setupAll();

	auto* ecs = m_engine->getECSManager();
	if (!ecs) {
		return;
	}

	const float W = static_cast<float>(presentWidth(*m_engine, window().width));
	const float H = static_cast<float>(presentHeight(*m_engine, window().height));
	const float margin = 16.f;
	const float gap = 6.f;
	const float inner = W - margin * 2.f;

	m_wheel.reserve(static_cast<size_t>(kWheel));
	for (int i = 0; i < kWheel; ++i) {
		m_wheel.push_back(rig::makeRect(0.f, 0.f, 8.f, 8.f, solid({1.f, 1.f, 1.f, 1.f}),
										"wheel-" + std::to_string(i)));
	}

	const auto probe = bookFrom(makeSeed(m_hue));
	const int n = static_cast<int>(probe.swatches.size());
	m_harmony.reserve(static_cast<size_t>(n));
	m_grey.reserve(static_cast<size_t>(n));
	for (int i = 0; i < n; ++i) {
		m_harmony.push_back(rig::makeRect(0.f, 0.f, 8.f, 8.f, solid({1.f, 1.f, 1.f, 1.f}),
										  "harmony-" + std::to_string(i)));
		m_grey.push_back(rig::makeRect(0.f, 0.f, 8.f, 8.f, solid({1.f, 1.f, 1.f, 1.f}),
									   "grey-" + std::to_string(i)));
	}

	m_inkBars.reserve(4);
	for (int i = 0; i < 4; ++i) {
		const glm::vec3 ink = i == 0   ? rigkit::color::kProcessCyan
							  : i == 1 ? rigkit::color::kProcessMagenta
							  : i == 2 ? rigkit::color::kProcessYellow
									   : rigkit::color::kProcessKey;
		m_inkBars.push_back(rig::makeRect(0.f, 0.f, 8.f, 8.f, solid({ink.r, ink.g, ink.b, 1.f}),
										  "ink-" + std::to_string(i)));
	}

	// Created last so oldest-on-top present keeps this field behind the strips.
	m_seedChip = rig::makeRect(0.f, 0.f, 8.f, 8.f, solid({1.f, 1.f, 1.f, 1.f}), "seed");
	ecs->addComponent<rigkit::ecs::CColor>(m_seedChip, rigkit::ecs::CColor{});

	const float hueH = 70.f;
	const float stripH = 48.f;
	const float greyH = 32.f;
	float y = margin;

	const float hueW = (inner - gap * static_cast<float>(kWheel - 1)) / static_cast<float>(kWheel);
	for (int i = 0; i < kWheel; ++i) {
		placeRect(*ecs, m_wheel[static_cast<size_t>(i)],
				  margin + static_cast<float>(i) * (hueW + gap), y, hueW, hueH);
	}
	y += hueH + 12.f;

	const float chipW = (inner - gap * static_cast<float>(n - 1)) / static_cast<float>(n);
	for (int i = 0; i < n; ++i) {
		const float x = margin + static_cast<float>(i) * (chipW + gap);
		placeRect(*ecs, m_harmony[static_cast<size_t>(i)], x, y, chipW, stripH);
		placeRect(*ecs, m_grey[static_cast<size_t>(i)], x, y + stripH + gap, chipW, greyH);
	}
	y += stripH + gap + greyH + 12.f;

	const float rest = std::max(80.f, H - margin - y);
	const float seedW = inner * 0.42f;
	placeRect(*ecs, m_seedChip, margin, y, seedW, rest);
	m_paperY = y;
	m_paperH = rest;
	const float inkX = margin + seedW + gap;
	const float inkSpan = inner - seedW - gap;
	const float inkW = (inkSpan - gap * 3.f) / 4.f;
	for (int i = 0; i < 4; ++i) {
		placeRect(*ecs, m_inkBars[static_cast<size_t>(i)],
				  inkX + static_cast<float>(i) * (inkW + gap), m_paperY, inkW, m_paperH);
	}

	m_library = ecs->createEntity("swatch-library");
	ecs->addComponent<rigkit::ecs::CSwatchLibrary>(m_library, probe);

	applySeed();
}

void ColorspaceApp::update(float dt) {
	m_hue = std::fmod(m_hue + dt * kHueSpeed + 360.f, 360.f);
	applySeed();
}

void ColorspaceApp::applySeed() {
	auto* ecs = m_engine ? m_engine->getECSManager() : nullptr;
	if (!ecs || m_seedChip == entt::null) {
		return;
	}

	const auto seed = makeSeed(m_hue);
	ecs->getComponent<rigkit::ecs::CColor>(m_seedChip) = seed;
	paint(*ecs, m_seedChip, seed.rgba);

	for (int i = 0; i < static_cast<int>(m_wheel.size()); ++i) {
		paint(*ecs, m_wheel[static_cast<size_t>(i)],
			  rigkit::color::shiftHue(seed.rgba, static_cast<float>(i) * 30.f));
	}

	const auto chips = chipColors(seed.rgba);
	auto& lib = ecs->getComponent<rigkit::ecs::CSwatchLibrary>(m_library);
	const int n = static_cast<int>(
		std::min({m_harmony.size(), m_grey.size(), lib.swatches.size(), chips.size()}));
	for (int i = 0; i < n; ++i) {
		const glm::vec4& rgba = chips[static_cast<size_t>(i)];
		lib.swatches[static_cast<size_t>(i)].color.rgba = rgba;
		rigkit::color::syncFromRgb(lib.swatches[static_cast<size_t>(i)].color);
		paint(*ecs, m_harmony[static_cast<size_t>(i)], rgba);
		paint(*ecs, m_grey[static_cast<size_t>(i)], rigkit::color::toGreyEquivalent(rgba));
	}

	const auto inks = rigkit::color::separateCmyk({seed.rgba.r, seed.rgba.g, seed.rgba.b});
	for (int i = 0; i < static_cast<int>(m_inkBars.size()) && i < 4; ++i) {
		const auto e = m_inkBars[static_cast<size_t>(i)];
		const auto& ink = inks[static_cast<size_t>(i)];
		paint(*ecs, e, {ink.rgb.r, ink.rgb.g, ink.rgb.b, 1.f});
		auto& rect = ecs->getComponent<rigkit::ecs::CRectangle>(e);
		auto& xf = ecs->getComponent<rigkit::ecs::CTransform>(e);
		rect.height = std::max(10.f, ink.coverage * m_paperH);
		xf.position.y = m_paperY + m_paperH - rect.height;
	}
}
