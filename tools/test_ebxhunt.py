"""Unit tests for tools/ebxhunt.py's `sub` argument handling (esc577): python tools/test_ebxhunt.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ebxhunt  # noqa: E402


class TestObjName(unittest.TestCase):
    def test_obj_basename_kept(self):
        self.assertEqual(ebxhunt.obj_name("vehicle__surfaces.obj"), "vehicle__surfaces.obj")
        self.assertEqual(ebxhunt.obj_name("build/ebxhunt/snap/vehicle__surfaces.obj"), "vehicle__surfaces.obj")

    def test_tu_name(self):
        self.assertEqual(ebxhunt.obj_name("vehicle/surfaces"), "vehicle__surfaces.obj")
        self.assertEqual(ebxhunt.obj_name("frontend/online/C_vt_003ABE7C"), "frontend__online__C_vt_003ABE7C.obj")

    def test_src_path(self):
        self.assertEqual(ebxhunt.obj_name("src/vehicle/surfaces.cpp"), "vehicle__surfaces.obj")
        self.assertEqual(ebxhunt.obj_name("src\\traffic\\traffic_003.cpp"), "traffic__traffic_003.obj")
        absolute = os.path.join(ebxhunt.ROOT, "src", "audio", "audioengine.cpp")
        self.assertEqual(ebxhunt.obj_name(absolute), "audio__audioengine.obj")

    def test_names_of_missing_dir(self):
        self.assertEqual(ebxhunt.names_of(os.path.join(ebxhunt.WORK, "no_such_dir")), {})


if __name__ == "__main__":
    unittest.main()
