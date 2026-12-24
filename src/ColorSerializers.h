#pragma once

#include "ecs/ComponentSerializerRegistry.h"

namespace rigkit {
namespace ecs {
struct CColor;
}

namespace color {

/**
 * @brief Write @p c as a `rig.paint.solid` object into @p j.
 * @details Always writes `rgba`. Writes `cmyk` only when the print quad is the truth: a
 * CMYK-authored colour (so CMYK paper white `0,0,0,0` survives) or a spot `ink`. An
 * RGB-authored colour's CMYK lane is derived, so it is not stored.
 * Writes `ink` and the overprint flags only when set. Use this for every component that
 * stores a `CColor`, so a colour has one wire shape everywhere.
 */
void writeColorJson(project::ordered_json& j, const ecs::CColor& c);

/**
 * @brief Read a colour into @p c from `rig.paint.solid` or a legacy `[r, g, b, a]` array.
 * @details An object carrying `cmyk` makes the colour CMYK-authored (`model` CMYK), because
 * the wire has no model field, and `cmyk` only travels when print values matter. A bare
 * array fills `rgba` and leaves the other fields as they were. Missing keys keep the
 * values already in @p c.
 */
void readColorJson(ecs::CColor& c, const project::ordered_json& j);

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
