#pragma once

namespace rigkit {
namespace project {
class ComponentSerializerRegistry;
}

namespace color {

/**
 * @brief Register color POD codecs on a document serializer registry.
 * @details Call from rigColorspace::setup with `ecs->serializers()`.
 * `CColor` speaks `rig.paint.solid`. Fill/stroke refs speak the Contract
 * paint pointers. `CSwatchLibrary` is still index-based, so it travels as
 * `x.rigkit.swatch_library` until it becomes an entity paint list.
 */
void registerProjectSerializers(project::ComponentSerializerRegistry& registry);

} // namespace color
} // namespace rigkit
