from __future__ import annotations

import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from scripts.verify_bedrock_binary import inspect_elf  # noqa: E402


def write_fixture(path: Path, *, machine: int = 183, truncate: int = 0) -> None:
    header = bytearray(64)
    header[:16] = b"\x7fELF" + bytes((2, 1, 1, 0)) + bytes(8)
    struct.pack_into("<H", header, 18, machine)
    struct.pack_into("<Q", header, 32, 64)   # e_phoff
    struct.pack_into("<Q", header, 40, 0)    # e_shoff: no section table
    struct.pack_into("<HHHHH", header, 52, 64, 56, 3, 64, 0)

    segments = (
        struct.pack("<IIQQQQQQ", 1, 5, 256, 0, 0, 16, 16, 16384),
        struct.pack("<IIQQQQQQ", 2, 6, 272, 16, 16, 8, 8, 8),
        struct.pack("<IIQQQQQQ", 4, 4, 280, 24, 24, 20, 20, 4),
    )
    note = struct.pack("<III", 4, 4, 3) + b"GNU\x00" + bytes.fromhex("deadbeef")
    image = bytes(header) + b"".join(segments)
    image += bytes(256 - len(image))
    image += bytes(16) + bytes(8) + note
    if truncate:
        image = image[:-truncate]
    path.write_bytes(image)


class BedrockElfValidatorTests(unittest.TestCase):
    def test_complete_aarch64_elf_and_build_id(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "libminecraftpe.so"
            write_fixture(path)
            report = inspect_elf(path)
            self.assertEqual(report.machine, 183)
            self.assertEqual(report.build_id, "deadbeef")
            self.assertEqual(report.file_size, 300)

    def test_truncated_program_segment_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "truncated.so"
            write_fixture(path, truncate=12)
            with self.assertRaisesRegex(ValueError, "references bytes"):
                inspect_elf(path)

    def test_non_aarch64_library_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "wrong-abi.so"
            write_fixture(path, machine=62)
            with self.assertRaisesRegex(ValueError, "expected AArch64"):
                inspect_elf(path)


if __name__ == "__main__":
    unittest.main()
