#include "rigColorspace.h"

#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "core/pack/PackRegistry.h"
#include "core/util/MSettings.h"
#include "ecs/MEcs.h"
#include "CColor.h"
#include "ColorPrefs.h"
#include "ColorSerializers.h"
#include "PaintSerializers.h"

#include <memory>
#include <spdlog/spdlog.h>

namespace rigkit {

rigColorspace::rigColorspace() : IPack("rigColorspace") {}

bool rigColorspace::init() {
	spdlog::info("[rigColorspace] init");
	return true;
}

void rigColorspace::setup() {
	auto* engine = getEngine();
	if (!engine) {
		return;
	}
	// Preferences > Color Management. Registering applies the saved values and runs
	// applyChanged, so the user's profiles folder is live before any picker opens.
	if (auto* settings = engine->getSettingsManager()) {
		settings->registerPreferences("rigColorspace.color", "Color Management",
									  &color::colorPrefs(),
									  []() { color::colorPrefs().applyChanged(); });
	}
	auto* ecs = engine->getECSManager();
	if (!ecs) {
		return;
	}
	ecs->registerComponent<ecs::CColor>("Color", true);
	ecs->registerComponent<ecs::CPaintFill>("PaintFill", true);
	ecs->registerComponent<ecs::CPaintStroke>("PaintStroke", true);
	ecs->registerComponent<ecs::CSwatchLibrary>("SwatchLibrary", true);

	color::registerProjectSerializers(ecs->serializers());
	color::registerPaintSerializers(ecs->serializers());

	spdlog::info("[rigColorspace] registered Color + PaintFill/Stroke + SwatchLibrary");
}

void rigColorspace::cleanup() {
	if (auto* engine = getEngine()) {
		if (auto* settings = engine->getSettingsManager()) {
			settings->unregisterPreferences("rigColorspace.color");
		}
	}
}

} // namespace rigkit

namespace {
struct rigColorspaceRegistrar {
	rigColorspaceRegistrar() {
		rigkit::PackRegistry::instance().addFactory("rigColorspace", []() {
			return std::shared_ptr<rigkit::IPack>(std::make_shared<rigkit::rigColorspace>());
		});
	}
};
static rigColorspaceRegistrar rigColorspace_auto_reg;
} // namespace
