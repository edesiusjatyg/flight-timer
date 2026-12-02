#!/usr/bin/env python3
"""Build Flight Timer's original deterministic low-poly passenger jet GLB."""

from __future__ import annotations

import argparse
import json
import math
import struct
from pathlib import Path


class MeshBuilder:
    def __init__(self) -> None:
        self.positions: list[tuple[float, float, float]] = []
        self.normals: list[tuple[float, float, float]] = []
        self.indices: list[int] = []

    def face(self, points: list[tuple[float, float, float]],
             center: tuple[float, float, float]) -> None:
        if len(points) < 3:
            return
        a, b, c = points[0], points[1], points[2]
        ab = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
        ac = (c[0] - a[0], c[1] - a[1], c[2] - a[2])
        normal = (ab[1] * ac[2] - ab[2] * ac[1],
                  ab[2] * ac[0] - ab[0] * ac[2],
                  ab[0] * ac[1] - ab[1] * ac[0])
        midpoint = tuple(sum(point[i] for point in points) / len(points)
                         for i in range(3))
        outward = tuple(midpoint[i] - center[i] for i in range(3))
        if sum(normal[i] * outward[i] for i in range(3)) < 0.0:
            points = list(reversed(points))
            a, b, c = points[0], points[1], points[2]
            ab = (b[0] - a[0], b[1] - a[1], b[2] - a[2])
            ac = (c[0] - a[0], c[1] - a[1], c[2] - a[2])
            normal = (ab[1] * ac[2] - ab[2] * ac[1],
                      ab[2] * ac[0] - ab[0] * ac[2],
                      ab[0] * ac[1] - ab[1] * ac[0])
        length = math.sqrt(sum(component * component for component in normal))
        if length < 1.0e-12:
            return
        normal = tuple(component / length for component in normal)
        for i in range(1, len(points) - 1):
            for point in (points[0], points[i], points[i + 1]):
                self.indices.append(len(self.positions))
                self.positions.append(point)
                self.normals.append(normal)


def fuselage() -> MeshBuilder:
    mesh = MeshBuilder()
    rings = [(-1.58, 0.012, 0.014), (-1.42, 0.095, 0.090),
             (-1.08, 0.165, 0.145), (-0.55, 0.205, 0.175),
             (0.25, 0.215, 0.185), (0.88, 0.185, 0.158),
             (1.28, 0.145, 0.132), (1.50, 0.085, 0.090),
             (1.56, 0.018, 0.030)]
    sides = 12
    ring_points = []
    for z, radius_x, radius_y in rings:
        ring_points.append([
            (radius_x * math.cos(2.0 * math.pi * i / sides),
             radius_y * math.sin(2.0 * math.pi * i / sides), z)
            for i in range(sides)
        ])
    for ring in range(len(ring_points) - 1):
        for side in range(sides):
            nxt = (side + 1) % sides
            mesh.face([ring_points[ring][side], ring_points[ring][nxt],
                       ring_points[ring + 1][nxt], ring_points[ring + 1][side]],
                      (0.0, 0.0, 0.0))
    mesh.face(ring_points[0], (0.0, 0.0, 0.0))
    mesh.face(ring_points[-1], (0.0, 0.0, 0.0))
    return mesh


def wings() -> MeshBuilder:
    mesh = MeshBuilder()

    def prism(sign: float, tip_x: float) -> None:
        root_front = (sign * 0.12, 0.045, -0.54)
        root_back = (sign * 0.56, 0.045, 0.61)
        tip_front = (sign * tip_x, 0.030, -0.08)
        tip_back = (sign * (tip_x + 0.08), 0.030, 0.39)
        lower = lambda point: (point[0], -point[1], point[2])
        root_front_bottom, root_back_bottom = lower(root_front), lower(root_back)
        tip_front_bottom, tip_back_bottom = lower(tip_front), lower(tip_back)
        faces = [
            [root_front, tip_front, tip_back, root_back],
            [root_front_bottom, root_back_bottom, tip_back_bottom, tip_front_bottom],
            [root_front, root_front_bottom, tip_front_bottom, tip_front],
            [root_back, tip_back, tip_back_bottom, root_back_bottom],
            [tip_front, tip_front_bottom, tip_back_bottom, tip_back],
            [root_front, root_back, root_back_bottom, root_front_bottom],
        ]
        for face in faces:
            mesh.face(face, (0.0, 0.0, 0.0))

    prism(-1.0, 1.40)
    prism(1.0, 1.40)
    return mesh


def tailplane() -> MeshBuilder:
    mesh = MeshBuilder()
    for sign in (-1.0, 1.0):
        polygon = [(sign * 0.08, 0.035, 1.00),
                   (sign * 0.77, 0.028, 1.19),
                   (sign * 0.82, 0.028, 1.52),
                   (sign * 0.38, 0.035, 1.43)]
        lower = [(x, -y, z) for x, y, z in polygon]
        center = (0.0, 0.0, 1.28)
        mesh.face(polygon, center)
        mesh.face(list(reversed(lower)), center)
        for i in range(len(polygon)):
            j = (i + 1) % len(polygon)
            mesh.face([polygon[i], lower[i], lower[j], polygon[j]], center)
    return mesh


def fin() -> MeshBuilder:
    mesh = MeshBuilder()
    side_a = [(-0.035, -0.015, 0.94), (-0.035, -0.015, 1.54),
              (-0.035, 0.52, 1.28), (-0.035, 0.46, 1.11)]
    side_b = [(0.035, y, z) for _, y, z in side_a]
    center = (0.0, 0.2, 1.25)
    mesh.face(side_a, center)
    mesh.face(list(reversed(side_b)), center)
    for i in range(len(side_a)):
        j = (i + 1) % len(side_a)
        mesh.face([side_a[i], side_b[i], side_b[j], side_a[j]], center)
    return mesh


def cockpit() -> MeshBuilder:
    mesh = MeshBuilder()
    longitudinal, around = 8, 10
    rings = []
    for i in range(longitudinal + 1):
        angle = -math.pi * 0.5 + math.pi * i / longitudinal
        z = -0.68 + 0.36 * math.sin(angle)
        ring_radius = math.cos(angle)
        rings.append([
            (0.142 * ring_radius * math.cos(2.0 * math.pi * j / around),
             0.178 + 0.112 * ring_radius * math.sin(2.0 * math.pi * j / around), z)
            for j in range(around)
        ])
    center = (0.0, 0.178, -0.68)
    for i in range(longitudinal):
        for j in range(around):
            nxt = (j + 1) % around
            mesh.face([rings[i][j], rings[i][nxt], rings[i + 1][nxt],
                       rings[i + 1][j]], center)
    mesh.face(rings[0], center)
    mesh.face(rings[-1], center)
    return mesh


def engine() -> MeshBuilder:
    mesh = MeshBuilder()
    sides = 10
    sections = [(-0.34, 0.072), (-0.27, 0.105), (0.18, 0.105),
                (0.29, 0.085), (0.34, 0.070)]
    rings = [[(radius * math.cos(2.0 * math.pi * j / sides),
               radius * math.sin(2.0 * math.pi * j / sides), z)
              for j in range(sides)] for z, radius in sections]
    for i in range(len(rings) - 1):
        for j in range(sides):
            nxt = (j + 1) % sides
            mesh.face([rings[i][j], rings[i][nxt], rings[i + 1][nxt],
                       rings[i + 1][j]], (0.0, 0.0, 0.0))
    mesh.face(rings[0], (0.0, 0.0, 0.0))
    mesh.face(rings[-1], (0.0, 0.0, 0.0))
    return mesh


class GlbWriter:
    def __init__(self) -> None:
        self.binary = bytearray()
        self.views: list[dict] = []
        self.accessors: list[dict] = []
        self.meshes: list[dict] = []

    def add_view(self, content: bytes, target: int) -> int:
        while len(self.binary) % 4:
            self.binary.append(0)
        offset = len(self.binary)
        self.binary.extend(content)
        self.views.append({"buffer": 0, "byteOffset": offset,
                           "byteLength": len(content), "target": target})
        return len(self.views) - 1

    def add_accessor(self, view: int, component_type: int, count: int,
                     kind: str, minimum=None, maximum=None) -> int:
        accessor = {"bufferView": view, "componentType": component_type,
                    "count": count, "type": kind}
        if minimum is not None:
            accessor["min"], accessor["max"] = minimum, maximum
        self.accessors.append(accessor)
        return len(self.accessors) - 1

    def add_mesh(self, name: str, builder: MeshBuilder, material: int) -> int:
        packed_positions = b"".join(struct.pack("<3f", *p) for p in builder.positions)
        packed_normals = b"".join(struct.pack("<3f", *n) for n in builder.normals)
        if max(builder.indices, default=0) <= 65535:
            packed_indices = struct.pack("<" + "H" * len(builder.indices), *builder.indices)
            component_type = 5123
        else:
            packed_indices = struct.pack("<" + "I" * len(builder.indices), *builder.indices)
            component_type = 5125
        position_view = self.add_view(packed_positions, 34962)
        normal_view = self.add_view(packed_normals, 34962)
        index_view = self.add_view(packed_indices, 34963)
        mins = [min(p[i] for p in builder.positions) for i in range(3)]
        maxs = [max(p[i] for p in builder.positions) for i in range(3)]
        position = self.add_accessor(position_view, 5126, len(builder.positions),
                                     "VEC3", mins, maxs)
        normal = self.add_accessor(normal_view, 5126, len(builder.normals), "VEC3")
        indices = self.add_accessor(index_view, component_type,
                                    len(builder.indices), "SCALAR")
        self.meshes.append({
            "name": name,
            "primitives": [{"attributes": {"POSITION": position, "NORMAL": normal},
                            "indices": indices, "material": material, "mode": 4}],
        })
        return len(self.meshes) - 1

    def write(self, output: Path) -> None:
        materials = [
            {"name": "Porcelain white", "pbrMetallicRoughness": {
                "baseColorFactor": [0.88, 0.91, 0.95, 1.0],
                "metallicFactor": 0.22, "roughnessFactor": 0.32}},
            {"name": "Midnight navy", "pbrMetallicRoughness": {
                "baseColorFactor": [0.055, 0.12, 0.22, 1.0],
                "metallicFactor": 0.27, "roughnessFactor": 0.38}},
            {"name": "Glacier teal glazing", "pbrMetallicRoughness": {
                "baseColorFactor": [0.12, 0.72, 0.78, 1.0],
                "metallicFactor": 0.18, "roughnessFactor": 0.22}},
            {"name": "Brushed titanium", "pbrMetallicRoughness": {
                "baseColorFactor": [0.34, 0.43, 0.52, 1.0],
                "metallicFactor": 0.58, "roughnessFactor": 0.31}},
        ]
        specs = [
            ("Tapered fuselage", fuselage(), 0, [0.0, 0.0, 0.0]),
            ("Swept main wings", wings(), 1, [0.0, -0.008, 0.0]),
            ("Tailplane", tailplane(), 1, [0.0, 0.0, 0.0]),
            ("Vertical tail fin", fin(), 2, [0.0, 0.0, 0.0]),
            ("Cockpit glazing", cockpit(), 2, [0.0, 0.0, 0.0]),
            ("Left turbofan", engine(), 3, [-0.56, -0.115, 0.18]),
            ("Right turbofan", engine(), 3, [0.56, -0.115, 0.18]),
        ]
        nodes = [{"name": "Flight Timer passenger aircraft",
                  "children": list(range(1, len(specs) + 1))}]
        for name, builder, material, translation in specs:
            mesh_index = self.add_mesh(name, builder, material)
            nodes.append({"name": name, "mesh": mesh_index,
                          "translation": translation})
        gltf = {
            "asset": {"version": "2.0", "generator": "scripts/create-airplane.py",
                      "copyright": "Flight Timer project team; CC0-1.0"},
            "scene": 0,
            "scenes": [{"name": "Flight Timer aircraft", "nodes": [0]}],
            "nodes": nodes,
            "meshes": self.meshes,
            "materials": materials,
            "buffers": [{"byteLength": len(self.binary)}],
            "bufferViews": self.views,
            "accessors": self.accessors,
        }
        json_chunk = json.dumps(gltf, separators=(",", ":"),
                                ensure_ascii=False).encode("utf-8")
        while len(json_chunk) % 4:
            json_chunk += b" "
        binary = bytes(self.binary)
        while len(binary) % 4:
            binary += b"\0"
        size = 12 + 8 + len(json_chunk) + 8 + len(binary)
        glb = (b"glTF" + struct.pack("<II", 2, size) +
               struct.pack("<I4s", len(json_chunk), b"JSON") + json_chunk +
               struct.pack("<I4s", len(binary), b"BIN\0") + binary)
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_bytes(glb)


def main() -> None:
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path,
                        default=root / "native/assets/airplane.glb")
    output = parser.parse_args().output
    GlbWriter().write(output)
    print(f"Wrote {output} ({output.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
