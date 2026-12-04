# rigColorspace

![preview](examples/example-colorspace/img/preview.png)

Portable **RGB + CMYK** color for editors, swatches, and SVG paints.

| Piece | Role |
|-------|------|
| `CColor` | Authoring model (RGB/CMYK), working-space tag, `rgba` + `cmyk` lanes, optional `ink` (Separation colorant) |
| `CPaintFill` / `CPaintStroke` | Drawable to paint entity refs (`rig.paint.fill` / `stroke`) |
| `CSwatch` / `CSwatchLibrary` | Document swatch book + active Fill/Stroke indices |
| `ColorConvert` | Pure RGB / CMYK and RGB / HSV bridges (preview / fallback formulas) |
| `ColorIcc` | Little CMS (`lcms2`, MIT) RGB to CMYK, CMYK to RGB, soft-proof, and gamut checks |
| `ColorLut` | GLES2-friendly 2D atlas LUT baking for soft-proof and CMYK preview |
| `ColorProfiles` | ICC profile root and well-known profile token resolver |
| `ColorTheory` | Grey value (WCAG luminance, 0-100 %), neutral-grey test, contrast ratio + AA/AAA, CIE Lab, grey-value retarget |
| `ColorHarmony` | Hue shift, saturation / value adjust, complementary, triadic, tetradic, analogous, split-complementary, monochromatic, and `appendHarmony` onto a swatch library |
| `ColorSeparation` | `Ink` (preview colour + coverage), process ink colours, `separateCmyk` for halftone and proof work |

DATA pack: POD + pure helpers + `.rig` codecs on **rigProject**. No ImGui, no
Draw systems, no GPU handles. Fetches [Little CMS](https://www.littlecms.com/) (`lcms2` 2.16, MIT) via CMake `FetchContent`. ICC conversion is export-time and LUT-bake only (Pi-cheap).

Units: RGB and CMYK channels are 0-1, hue is degrees 0-360, grey value is a 0-100
percentage, contrast ratio is 1-21, ink coverage is 0-1.

`separateCmyk` returns a fixed `std::array<Ink, 4>` so per-pixel and per-cell
separation stays allocation-free on Pi.

## Example

The example is a live poster: one seed hue, a 12-step strip, harmony chips, grey
equivalents, and CMYK bars. `rigSystems` presents the shapes; this pack only
supplies the colour data.

```bash
cmake -S examples/example-colorspace -B examples/example-colorspace/build
cmake --build examples/example-colorspace/build
```

From a RigKit checkout the same tree is
`packs/rigColorspace/examples/example-colorspace`.

## Smoke

```bash
cmake --build examples/example-colorspace/build --target colorspace_smoke
```

## License

MIT.

## Style

Follow the [RigKit Style Guide](https://github.com/rigkid/RigKit/blob/main/docs/style.md) (`./tools/format.sh`, `./tools/install-hooks.sh`).

[API/docs](https://rigkid.github.io/rigColorspace/)
