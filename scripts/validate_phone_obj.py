#!/usr/bin/env python3
"""Validate the Ephone source handset OBJ/MTL before packaging or renderer work."""

from __future__ import annotations

import argparse
import math
import sys
from dataclasses import dataclass
from pathlib import Path


@dataclass(frozen=True)
class MeshStats:
    vertices: int
    texture_coordinates: int
    normals: int
    faces: int
    groups: int
    materials: int
    bounds: tuple[tuple[float, float, float], tuple[float, float, float]]


def _parse_index(raw: str, count: int, field: str, line_no: int) -> int:
    try:
        index = int(raw)
    except ValueError as exc:
        raise ValueError(f"OBJ line {line_no}: invalid {field} index {raw!r}") from exc
    if index == 0:
        raise ValueError(f"OBJ line {line_no}: {field} index zero is invalid")
    resolved = index - 1 if index > 0 else count + index
    if resolved < 0 or resolved >= count:
        raise ValueError(
            f"OBJ line {line_no}: {field} index {index} is outside 1..{count}"
        )
    return resolved


def read_materials(path: Path) -> set[str]:
    if not path.is_file():
        raise FileNotFoundError(f"Material library not found: {path}")
    names: set[str] = set()
    for line_no, raw_line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        parts = raw_line.strip().split()
        if not parts or parts[0].startswith("#"):
            continue
        if parts[0] == "newmtl":
            if len(parts) < 2:
                raise ValueError(f"MTL line {line_no}: newmtl requires a name")
            name = " ".join(parts[1:])
            if name in names:
                raise ValueError(f"MTL line {line_no}: duplicate material {name!r}")
            names.add(name)
    if not names:
        raise ValueError(f"No newmtl entries found in {path}")
    return names


def validate_obj(obj_path: Path, mtl_path: Path) -> MeshStats:
    materials = read_materials(mtl_path)
    vertices: list[tuple[float, float, float]] = []
    texcoords: list[tuple[float, ...]] = []
    normals: list[tuple[float, float, float]] = []
    used_materials: set[str] = set()
    groups: set[str] = set()
    faces = 0
    object_seen = False

    if not obj_path.is_file():
        raise FileNotFoundError(f"OBJ file not found: {obj_path}")

    for line_no, raw_line in enumerate(obj_path.read_text(encoding="utf-8").splitlines(), 1):
        parts = raw_line.strip().split()
        if not parts or parts[0].startswith("#"):
            continue

        directive, values = parts[0], parts[1:]
        if directive == "v":
            if len(values) < 3:
                raise ValueError(f"OBJ line {line_no}: vertex requires x/y/z")
            vertex = tuple(float(value) for value in values[:3])
            if not all(math.isfinite(value) for value in vertex):
                raise ValueError(f"OBJ line {line_no}: non-finite vertex")
            vertices.append(vertex)
        elif directive == "vt":
            if len(values) < 2:
                raise ValueError(f"OBJ line {line_no}: texture coordinate requires u/v")
            uv = tuple(float(value) for value in values[:3])
            if not all(math.isfinite(value) for value in uv):
                raise ValueError(f"OBJ line {line_no}: non-finite texture coordinate")
            texcoords.append(uv)
        elif directive == "vn":
            if len(values) < 3:
                raise ValueError(f"OBJ line {line_no}: normal requires x/y/z")
            normal = tuple(float(value) for value in values[:3])
            if not all(math.isfinite(value) for value in normal):
                raise ValueError(f"OBJ line {line_no}: non-finite normal")
            normals.append(normal)
        elif directive == "mtllib":
            if not values:
                raise ValueError(f"OBJ line {line_no}: empty mtllib directive")
            declared = {Path(value).name for value in values}
            if mtl_path.name not in declared:
                raise ValueError(
                    f"OBJ line {line_no}: expected material library {mtl_path.name!r}"
                )
        elif directive == "o":
            object_seen = bool(values)
        elif directive == "g":
            if values:
                groups.add(" ".join(values))
        elif directive == "usemtl":
            if not values:
                raise ValueError(f"OBJ line {line_no}: empty usemtl directive")
            name = " ".join(values)
            if name not in materials:
                raise ValueError(f"OBJ line {line_no}: undefined material {name!r}")
            used_materials.add(name)
        elif directive == "f":
            if len(values) < 3:
                raise ValueError(f"OBJ line {line_no}: face has fewer than 3 vertices")
            if not used_materials:
                raise ValueError(f"OBJ line {line_no}: face has no active material")
            for item in values:
                fields = item.split("/")
                if len(fields) > 3 or not fields[0]:
                    raise ValueError(f"OBJ line {line_no}: invalid face reference {item!r}")
                _parse_index(fields[0], len(vertices), "vertex", line_no)
                if len(fields) >= 2 and fields[1]:
                    _parse_index(fields[1], len(texcoords), "texture", line_no)
                if len(fields) == 3 and fields[2]:
                    _parse_index(fields[2], len(normals), "normal", line_no)
            faces += 1
        elif directive in {"s", "usemap"}:
            # Smoothing groups and legacy map labels do not alter geometry validation.
            continue
        else:
            raise ValueError(f"OBJ line {line_no}: unsupported directive {directive!r}")

    if not object_seen:
        raise ValueError("OBJ has no named object")
    if len(vertices) < 8 or len(texcoords) < 4 or len(normals) < 6 or faces < 6:
        raise ValueError("OBJ geometry is incomplete")
    if len(groups) < 8:
        raise ValueError(f"Expected at least 8 named mesh groups; found {len(groups)}")
    if not used_materials:
        raise ValueError("OBJ does not reference any MTL materials")

    mins = tuple(min(vertex[i] for vertex in vertices) for i in range(3))
    maxs = tuple(max(vertex[i] for vertex in vertices) for i in range(3))
    dimensions = tuple(maxs[i] - mins[i] for i in range(3))

    # Handset local axes: X = width, Y = height, Z = thickness including protrusions.
    limits = ((7.5, 8.5), (15.0, 16.2), (0.7, 1.3))
    axes = ("width/X", "height/Y", "thickness/Z")
    for axis, value, (low, high) in zip(axes, dimensions, limits):
        if not low <= value <= high:
            raise ValueError(
                f"Unexpected handset {axis}: {value:.3f} cm (expected {low}..{high})"
            )

    return MeshStats(
        vertices=len(vertices),
        texture_coordinates=len(texcoords),
        normals=len(normals),
        faces=faces,
        groups=len(groups),
        materials=len(used_materials),
        bounds=(mins, maxs),
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    root = Path(__file__).resolve().parents[1]
    parser.add_argument("--obj", type=Path, default=root / "assets/phone/phone.obj")
    parser.add_argument("--mtl", type=Path, default=root / "assets/phone/phone.mtl")
    args = parser.parse_args()

    try:
        stats = validate_obj(args.obj.resolve(), args.mtl.resolve())
    except (OSError, ValueError) as exc:
        print(f"Ephone model validation failed: {exc}", file=sys.stderr)
        return 1

    print(
        "Ephone handset OBJ valid: "
        f"{stats.vertices} vertices, {stats.texture_coordinates} UVs, "
        f"{stats.normals} normals, {stats.faces} faces, "
        f"{stats.groups} groups, {stats.materials} materials"
    )
    print(f"Bounds (cm): min={stats.bounds[0]}, max={stats.bounds[1]}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
