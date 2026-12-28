#!/usr/bin/env python3
"""Verify that a supplied Minecraft Bedrock Android ELF is complete and AArch64."""

from __future__ import annotations

import argparse
import struct
import sys
from dataclasses import dataclass
from pathlib import Path

ELF_MAGIC = b"\x7fELF"
ELFCLASS64 = 2
ELFDATA2LSB = 1
EM_AARCH64 = 183
PT_LOAD = 1
PT_DYNAMIC = 2
PT_NOTE = 4

@dataclass(frozen=True)
class Segment:
    kind: int
    offset: int
    file_size: int
    memory_size: int

    @property
    def file_end(self) -> int:
        return self.offset + self.file_size


@dataclass(frozen=True)
class ElfReport:
    file_size: int
    machine: int
    segments: tuple[Segment, ...]
    build_id: str | None
    section_table_size: int


def _align4(value: int) -> int:
    return (value + 3) & ~3


def _parse_build_id(stream, segments: tuple[Segment, ...]) -> str | None:
    for segment in segments:
        if segment.kind != PT_NOTE or not segment.file_size:
            continue
        stream.seek(segment.offset)
        remaining = segment.file_size
        while remaining >= 12:
            header = stream.read(12)
            if len(header) != 12:
                break
            name_size, desc_size, note_type = struct.unpack("<III", header)
            consumed = 12
            name = stream.read(name_size)
            consumed += name_size
            name_padding = _align4(name_size) - name_size
            if name_padding:
                stream.read(name_padding)
                consumed += name_padding
            desc = stream.read(desc_size)
            consumed += desc_size
            desc_padding = _align4(desc_size) - desc_size
            if desc_padding:
                stream.read(desc_padding)
                consumed += desc_padding
            if len(name) != name_size or len(desc) != desc_size or consumed > remaining:
                break
            remaining -= consumed
            if name.rstrip(b"\x00") == b"GNU" and note_type == 3 and desc:
                return desc.hex()
    return None


def inspect_elf(path: Path) -> ElfReport:
    file_size = path.stat().st_size
    with path.open("rb") as stream:
        header = stream.read(64)
        if len(header) != 64 or header[:4] != ELF_MAGIC:
            raise ValueError("input is not a complete ELF64 header")
        if header[4] != ELFCLASS64:
            raise ValueError(f"expected ELF64 (class=2), received class={header[4]}")
        if header[5] != ELFDATA2LSB:
            raise ValueError(f"expected little-endian ELF (data=1), received data={header[5]}")

        machine = struct.unpack_from("<H", header, 18)[0]
        if machine != EM_AARCH64:
            raise ValueError(f"expected AArch64 (e_machine=183), received {machine}")

        phoff = struct.unpack_from("<Q", header, 32)[0]
        shoff = struct.unpack_from("<Q", header, 40)[0]
        ehsize, phentsize, phnum, shentsize, shnum = struct.unpack_from("<HHHHH", header, 52)

        if ehsize < 64:
            raise ValueError(f"invalid ELF header size {ehsize}")
        if phnum and phentsize < 56:
            raise ValueError(f"invalid program-header entry size {phentsize}")
        ph_table_end = phoff + phentsize * phnum
        if ph_table_end > file_size:
            raise ValueError(
                f"program-header table ends at {ph_table_end:,}, file ends at {file_size:,}"
            )

        segments: list[Segment] = []
        for index in range(phnum):
            stream.seek(phoff + index * phentsize)
            raw = stream.read(56)
            if len(raw) != 56:
                raise ValueError(f"program header {index} is truncated")
            kind, _flags, offset, _vaddr, _paddr, filesz, memsz, _align = struct.unpack(
                "<IIQQQQQQ", raw
            )
            segment = Segment(kind, offset, filesz, memsz)
            segments.append(segment)
            if segment.file_end > file_size:
                raise ValueError(
                    f"program header {index} type=0x{kind:x} references "
                    f"bytes {offset:,}..{segment.file_end:,}, "
                    f"but file size is {file_size:,}"
                )
            if filesz > memsz and kind == PT_LOAD:
                raise ValueError(f"PT_LOAD segment {index} has p_filesz greater than p_memsz")

        section_table_size = shentsize * shnum
        if shnum:
            if shentsize < 64:
                raise ValueError(f"invalid section-header entry size {shentsize}")
            section_table_end = shoff + section_table_size
            if section_table_end > file_size:
                raise ValueError(
                    f"section-header table ends at {section_table_end:,}, "
                    f"file ends at {file_size:,}"
                )

        build_id = _parse_build_id(stream, tuple(segments))
        if not any(segment.kind == PT_LOAD for segment in segments):
            raise ValueError("ELF has no PT_LOAD segments")
        if not any(segment.kind == PT_DYNAMIC for segment in segments):
            raise ValueError("ELF has no PT_DYNAMIC segment")

    return ElfReport(file_size, machine, tuple(segments), build_id, section_table_size)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("library", type=Path, help="path to libminecraftpe.so")
    args = parser.parse_args()
    try:
        report = inspect_elf(args.library)
    except (OSError, ValueError) as exc:
        print(f"Bedrock ELF validation failed: {exc}", file=sys.stderr)
        return 1

    load_count = sum(segment.kind == PT_LOAD for segment in report.segments)
    print(f"ELF is structurally complete: {args.library}")
    print(f"File size: {report.file_size:,} bytes; AArch64; PT_LOAD segments: {load_count}")
    print(f"Build ID: {report.build_id or 'not present in PT_NOTE'}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
