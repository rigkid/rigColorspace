#pragma once

/**
 * @file
 * @brief `.rig` codecs for the @c rig.paint\.* reference PODs in **rigComponent**.
 */

namespace rigkit {
namespace project {
class ComponentSerializerRegistry;
}

namespace color {

/**
 * @brief File the paint-reference codecs on a document registry.
 * @details Call from `rigColorspace::setup` with `ecs->serializers()`, beside
 * `registerProjectSerializers`. Covers `CPaintClip`, `CPaintMask`,
 * `CPaintMarkers`, `CPaintMarker`, `CPaintPattern`, `CPaintOrder`,
 * `CPaintFilter`, `CPaintFilterStep`, and `CPaintLibrary` (gradients, as
 * `x.rigkit.paint_library`). Entity handles stored in these PODs are rewritten
 * after load. Solid / fill / stroke colour codecs stay in
 * `registerProjectSerializers`. It does not register the components.
 */
void registerPaintSerializers(project::ComponentSerializerRegistry& registry);

} // namespace color
} // namespace rigkit
