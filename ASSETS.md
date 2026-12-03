# Native asset and data provenance

All active application assets are bundled by `native/resources.qrc`; no runtime
URL download or font CDN is used.

- `public/earth.jpg`: retained 1440×720 NASA Earth(A) texture from the official
  [NASA 3D Resources repository](https://github.com/nasa/NASA-3D-Resources/tree/master/Images%20and%20Textures/Earth%20(A)).
  [NASA media guidelines](https://www.nasa.gov/nasa-brand-center/images-and-media/)
  apply; endorsement is not implied. The image is vertically mirrored at GPU
  upload to align the UV convention, not modified on disk.
- `native/assets/airplane.glb`: adapted Tevy Twin-Jet Airliner v1 LOD1, listed
  CC0 by its [publisher](https://tevy.dev/models/narrowbody-airliner). Prepared
  by `scripts/airplane/prepare.mjs` as a self-contained uncompressed GLB, with
  material colors and the wheel assemblies removed for cruise. Imported through
  Assimp at runtime. [AIRPLANE_LICENSE.md](native/assets/AIRPLANE_LICENSE.md)
  records the pinned source, checksums, conversion and license.
- `native/assets/fonts/Manrope.ttf`: unmodified Google Fonts Manrope variable font,
  SIL Open Font License1.1. Full license and source are in
  [native/assets/fonts/](native/assets/fonts/).
- `native/shaders/`: project GLSL330 shaders authored during implementation.
- `native/assets/routes.json`: six PRD reference routes. OurAirports-derived airport
  data is public domain; [docs/CATALOG.md](docs/CATALOG.md) records current checks
  and inherited duration-source limitations.
- `native/assets/credits.json`: four final names/NIMs explicitly supplied by the
  user on 2026-12-03; included in the rebuilt Linux app. The current v5.1 Windows build also bundles these entries.

The legacy Three.js procedural airplane and Google Fonts CSS import are used only
by the superseded web implementation, not the native application. Qt/Assimp/NSIS
and compiler-runtime notices are collected by the Windows packaging scripts.
