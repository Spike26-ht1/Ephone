#!/usr/bin/env python3
"""Create and validate a LeviLauncher .levipack for Ephone."""

from __future__ import annotations

import argparse
import json
import re
import struct
import sys
import zipfile
from pathlib import Path
from tempfile import TemporaryDirectory

VALUE_PATTERN = re.compile(
    r'^\s*inline\s+constexpr\s+std::string_view\s+'
    r'(Name|Author|Description|Version)\s*=\s*"((?:\\\\.|[^"\\\\])*)";\s*$'
)
REQUIRED_VALUES = ("Name", "Author", "Description", "Version")
EXPECTED_FILES = {"manifest.json", "libEphone.so", "resources/minecraft.ttf"}


def parse_version(path: Path) -> dict[str, str]:
    values: dict[str, str] = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        match = VALUE_PATTERN.match(line)
        if match:
            values[match.group(1)] = bytes(match.group(2), "utf-8").decode("unicode_escape")
    missing = [key for key in REQUIRED_VALUES if not values.get(key)]
    if missing:
        raise ValueError("Missing version metadata: " + ", ".join(missing))
    return values


def validate_arm64_elf(path: Path) -> None:
    with path.open("rb") as stream:
        header = stream.read(64)
    if len(header) < 20 or header[:4] != b"\x7fELF":
        raise ValueError(f"Not an ELF shared library: {path}")
    if header[4] != 2:
        raise ValueError("Ephone must be built as ELF64")
    if header[5] != 1:
        raise ValueError("Ephone must use little-endian ELF")
    machine = struct.unpack_from("<H", header, 18)[0]
    if machine != 183:
        raise ValueError(f"Expected AArch64 ELF (183), got e_machine={machine}")


def build_manifest(values: dict[str, str]) -> dict[str, object]:
    if values["Name"] != "Ephone":
        raise ValueError("Package identity must be Ephone")
    return {
        "type": "preload-native",
        "name": values["Name"],
        "author": values["Author"],
        "description": values["Description"],
        "version": values["Version"],
        "minecraft_versions": ["1.26.71*"],
        "entry": "libEphone.so",
        "overwrite_files": ["resources/minecraft.ttf"],
        "overwrite_folders": [],
    }


def write_package(library: Path, font: Path, version_header: Path, output: Path) -> None:
    for path in (library, font, version_header):
        if not path.is_file():
            raise FileNotFoundError(f"Package input not found: {path}")
    validate_arm64_elf(library)
    manifest = build_manifest(parse_version(version_header))
    output.parent.mkdir(parents=True, exist_ok=True)

    with TemporaryDirectory(dir=output.parent) as temp_dir:
        temporary = Path(temp_dir) / output.name
        with zipfile.ZipFile(temporary, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
            archive.writestr("manifest.json", json.dumps(manifest, indent=2) + "\n")
            archive.write(library, "libEphone.so")
            archive.write(font, "resources/minecraft.ttf")

        with zipfile.ZipFile(temporary, "r") as archive:
            names = set(archive.namelist())
            if names != EXPECTED_FILES:
                raise RuntimeError(f"Unexpected package entries: {sorted(names)}")
            if archive.testzip() is not None:
                raise RuntimeError("Package CRC validation failed")
            packaged_manifest = json.loads(archive.read("manifest.json"))
            if packaged_manifest != manifest:
                raise RuntimeError("Manifest verification failed")
            if archive.getinfo("libEphone.so").file_size != library.stat().st_size:
                raise RuntimeError("Packaged native library size mismatch")
            if archive.getinfo("resources/minecraft.ttf").file_size != font.stat().st_size:
                raise RuntimeError("Packaged font size mismatch")

        temporary.replace(output)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library", required=True, type=Path)
    parser.add_argument("--font", required=True, type=Path)
    parser.add_argument("--version-header", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    try:
        write_package(args.library.resolve(), args.font.resolve(),
                      args.version_header.resolve(), args.output.resolve())
    except Exception as error:
        print(f"Ephone package error: {error}", file=sys.stderr)
        return 1
    print(f"Created {args.output.resolve()}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
