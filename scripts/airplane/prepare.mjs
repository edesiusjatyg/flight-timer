import { NodeIO } from '@gltf-transform/core';
import { ALL_EXTENSIONS } from '@gltf-transform/extensions';
import { dequantize, prune } from '@gltf-transform/functions';
import { MeshoptDecoder } from 'meshoptimizer';
import { createHash } from 'node:crypto';
import { readFile } from 'node:fs/promises';

// Build-time adaptation only. The Qt app imports the resulting uncompressed GLB.
const [source, output] = process.argv.slice(2);
if (!source || !output) throw new Error('Usage: node prepare.mjs <Tevy v1 LOD1.glb> <output.glb>');
const bytes = await readFile(source);
const sourceHash = createHash('sha256').update(bytes).digest('hex');
if (sourceHash !== '5782f2eb63717e2fa89ae5bc26a435b91c5dec92b57297ae05bb935d7918a735') {
  throw new Error('Unexpected source file: use the pinned Tevy v1 LOD1 download.');
}
await MeshoptDecoder.ready;
const io = new NodeIO().registerExtensions(ALL_EXTENSIONS).registerDependencies({'meshopt.decoder': MeshoptDecoder});
const doc = await io.readBinary(bytes);
await doc.transform(dequantize());
// Material colors and separate geometry preserve the livery, glazing and fans.
// Our renderer does not sample model textures or PBR material extensions.
for (const t of doc.getRoot().listTextures()) t.dispose();
for (const ext of doc.getRoot().listExtensionsUsed()) ext.dispose();
const root=doc.getRoot().listNodes().find(n=>n.getName()==='narrowbody-airliner');
root.setRotation([0,1,0,0]);
// The bundled scene represents cruise, with the wheel assemblies stowed.
for (const name of ['gear_main_L','gear_main_R','gear_nose']) {
 const n=doc.getRoot().listNodes().find(n=>n.getName()===name);
 for(const c of n.listChildren()) c.dispose();
 n.dispose();
}
await doc.transform(prune());
await io.write(output,doc);
console.log('nodes',doc.getRoot().listNodes().length,'meshes',doc.getRoot().listMeshes().length);
