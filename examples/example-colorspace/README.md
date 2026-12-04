# example-colorspace

A seed hue drives the rest: a 12-step strip (`shiftHue`), a swatch row from
`appendHarmony`, grey-value equivalents, and CMYK coverage bars.

```bash
cmake -S . -B build
cmake --build build
./build/bin/example-colorspace
```

Windows preview shot:

```powershell
powershell -File ./capture-preview.ps1
```

See [pack README](../../README.md).
