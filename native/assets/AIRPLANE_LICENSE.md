# Airplane model provenance and license

`airplane.glb` is a Flight Timer adaptation of **Twin-Jet Airliner** by **Tevy**,
version 1 (2026-10-27), LOD1. The publisher lists it under **CC0 1.0 Universal**.
The user selected this aircraft on 2026-12-03.

- Publisher / license declaration: <https://tevy.dev/models/narrowbody-airliner>
- Pinned source: <https://tevy.dev/models/narrowbody-airliner/v1/lod1.glb>
- License: <https://creativecommons.org/publicdomain/zero/1.0/>
- Legal text: <https://creativecommons.org/publicdomain/zero/1.0/legalcode>
- Original download: 678,336 bytes, SHA-256
  `5782f2eb63717e2fa89ae5bc26a435b91c5dec92b57297ae05bb935d7918a735`.
- Bundled adaptation: 1,002,076 bytes, SHA-256
  `62b7b0979784f49efec79700c55be902846f040d30a52663eafc96bf3e1de87e`.

Build-time changes: decode meshopt compression, expand quantized attributes,
remove embedded KTX2 textures and unsupported PBR extensions while retaining
material colors, remove the three wheel assemblies for the cruise presentation,
and rotate the aircraft 180° around Y. Cabin windows, cockpit glazing, engine
fans, winglets and the unbranded blue/white livery remain separate geometry or
material colors. This is a simplified material presentation of the source asset.
The bundled GLB needs no external file, network request or decoder at runtime.

Reproduce with Node.js 22+:

```sh
npm ci --prefix scripts/airplane --ignore-scripts
node scripts/airplane/prepare.mjs /path/to/tevy-v1-lod1.glb /tmp/airplane.glb
sha256sum /tmp/airplane.glb
```

The preparation script refuses input with a different source checksum. Its
dependencies are development tools, separate from the legacy web application.
The result has `+Y` up and the nose along `-Z`; Assimp traverses its transforms
before the renderer aligns the nose with the route tangent. The loader imports
78 material-split triangle meshes. CC0 permits this adaptation; provenance is
retained here even though attribution is not required by CC0.
