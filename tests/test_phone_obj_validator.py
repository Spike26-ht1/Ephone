from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from scripts.validate_phone_obj import validate_obj  # noqa: E402


class PhoneObjValidatorTests(unittest.TestCase):
    def test_repository_handset_asset_is_valid(self) -> None:
        stats = validate_obj(ROOT / "assets/phone/phone.obj", ROOT / "assets/phone/phone.mtl")
        self.assertGreaterEqual(stats.vertices, 8)
        self.assertGreaterEqual(stats.faces, 6)
        self.assertGreaterEqual(stats.groups, 8)
        self.assertGreaterEqual(stats.materials, 1)

    def test_zero_face_index_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            mtl = root / "phone.mtl"
            obj = root / "phone.obj"
            mtl.write_text("newmtl body\n", encoding="utf-8")
            obj.write_text(
                "mtllib phone.mtl\n"
                "o invalid\n"
                "g body\n"
                "usemtl body\n"
                "v 0 0 0\n"
                "v 1 0 0\n"
                "v 0 1 0\n"
                "vt 0 0\n"
                "vt 1 0\n"
                "vt 0 1\n"
                "vn 0 0 1\n"
                "f 0/1/1 2/2/1 3/3/1\n",
                encoding="utf-8",
            )
            with self.assertRaisesRegex(ValueError, "index zero"):
                validate_obj(obj, mtl)

    def test_unknown_material_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            mtl = root / "phone.mtl"
            obj = root / "phone.obj"
            mtl.write_text("newmtl body\n", encoding="utf-8")
            obj.write_text(
                "mtllib phone.mtl\n"
                "o invalid\n"
                "usemtl missing_material\n",
                encoding="utf-8",
            )
            with self.assertRaisesRegex(ValueError, "undefined material"):
                validate_obj(obj, mtl)


if __name__ == "__main__":
    unittest.main()
