#include "rigColorspace.h"

#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "core/pack/PackRegistry.h"
#include "ecs/MEcs.h"
#include "CColor.h"
#include "ColorSerializers.h"
#include "rigProject.h"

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
	auto* ecs = engine->getECSManager();
	if (!ecs) {
		return;
	}
	ecs->registerComponent<ecs::CColor>("Color", true);
	ecs->registerComponent<ecs::CPaintFill>("PaintFill", true);
	ecs->registerComponent<ecs::CPaintStroke>("PaintStroke", true);
	ecs->registerComponent<ecs::CSwatchLibrary>("SwatchLibrary", true);

	if (auto* packs = engine->getPackManager()) {
		if (auto doc = std::dynamic_pointer_cast<rigProject>(packs->getPack("rigProject"))) {
			color::registerProjectSerializers(doc->serializer().registry());
			spdlog::info("[rigColorspace] registered color codecs on rigProject");
		} else {
			spdlog::warn("[rigColorspace] rigProject not loaded - .rig codecs skipped");
		}
	}

	spdlog::info("[rigColorspace] registered Color + PaintFill/Stroke + SwatchLibrary");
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
