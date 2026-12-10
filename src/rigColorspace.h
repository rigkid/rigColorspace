#pragma once

#include "core/pack/IPack.h"
namespace rigkit {

/**
 * @brief Portable color + swatch library (RGB / CMYK) for editors and paints.
 * @details DATA pack: POD components plus pure helpers for conversion
 * (`ColorConvert`), ICC transforms via Little CMS (`ColorIcc`), LUT atlas baking
 * (`ColorLut`), profile discovery (`ColorProfiles`), grey value and contrast
 * (`ColorTheory`), palette harmonies (`ColorHarmony`), and CMYK ink separation
 * (`ColorSeparation`). Setup files `.rig` codecs (colour, plus the `rig.paint.*`
 * reference PODs) on `MEcs::serializers()`. No ImGui, no Draw systems.
 */
class rigColorspace : public IPack {
  public:
	rigColorspace();
	bool init() override;
	void setup() override;
};

} // namespace rigkit
