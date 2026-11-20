"""Tests for the `_variant_*` scratch-file handling (tools/scratchfiles.py, variants.py, gate.py, progress.py,
ltcgfull.py): python tools/test_scratchfiles.py"""
import os
import re
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import scratchfiles  # noqa: E402
import variants  # noqa: E402


def dead_pid():
    p = subprocess.Popen([sys.executable, "-c", "pass"])
    p.wait()
    return p.pid


class Names(unittest.TestCase):
    def test_is_variant(self):
        self.assertTrue(scratchfiles.is_variant_scratch("src/render/_variant_123_0.cpp"))
        self.assertTrue(scratchfiles.is_variant_scratch("src\\render\\_variant_123_0.cpp"))
        self.assertFalse(scratchfiles.is_variant_scratch("src/render/skids.cpp"))
        self.assertFalse(scratchfiles.is_variant_scratch("src/_variants/skids.cpp"))

    def test_pid(self):
        self.assertEqual(scratchfiles.variant_pid("src/a/_variant_4242_3.cpp"), 4242)
        self.assertIsNone(scratchfiles.variant_pid("src/a/_variant_x.cpp"))


class Pids(unittest.TestCase):
    def test_self_alive(self):
        self.assertTrue(scratchfiles.pid_alive(os.getpid()))

    def test_parent_alive(self):
        self.assertTrue(scratchfiles.pid_alive(os.getppid()))

    def test_dead(self):
        self.assertFalse(scratchfiles.pid_alive(dead_pid()))

    def test_bad(self):
        self.assertFalse(scratchfiles.pid_alive(0))
        self.assertFalse(scratchfiles.pid_alive(None))


class Stale(unittest.TestCase):
    def test_only_dead_pids_removed(self):
        with tempfile.TemporaryDirectory() as root:
            d = os.path.join(root, "src", "render")
            os.makedirs(d)
            dead = os.path.join(d, f"_variant_{dead_pid()}_0.cpp")
            live = os.path.join(d, f"_variant_{os.getpid()}_1.cpp")
            nopid = os.path.join(d, "_variant_keep.cpp")
            real = os.path.join(d, "skids.cpp")
            for f in (dead, live, nopid, real):
                open(f, "w").write("// FUNCTION: 0x0003b430\n")
            self.assertEqual(scratchfiles.stale_variants(root), [dead])
            self.assertEqual(scratchfiles.remove_stale_variants(root), [dead])
            self.assertFalse(os.path.exists(dead))
            for f in (live, nopid, real):
                self.assertTrue(os.path.exists(f))


class Variants(unittest.TestCase):
    def test_path_under_build(self):
        p = variants.variant_path("render/skids", 2, pid=77)
        rel = os.path.relpath(p, variants.ROOT).replace("\\", "/")
        self.assertEqual(rel, "build/variants/render__skids/run_77/2/skids.cpp")
        self.assertFalse(scratchfiles.is_variant_scratch(p))

    def test_harness_outdir(self):
        p = variants.variant_path("render/skids", 0, pid=77)
        self.assertEqual(os.path.basename(variants.harness_outdir(p)), "build__variants__render__skids__run_77__0__skids")

    def test_cleanup_removes_registered(self):
        with tempfile.TemporaryDirectory() as t:
            run, out = os.path.join(t, "run"), os.path.join(t, "hout")
            os.makedirs(os.path.join(run, "0"))
            os.makedirs(out)
            variants._CLEAN.append((run, [out]))
            variants.cleanup()
            self.assertFalse(os.path.exists(run))
            self.assertFalse(os.path.exists(out))
            self.assertEqual(variants._CLEAN, [])

    def test_copies_sibling_includes(self):
        with tempfile.TemporaryDirectory() as t:
            s, d = os.path.join(t, "src"), os.path.join(t, "dst")
            os.makedirs(s)
            os.makedirs(d)
            for n in ("vehicleids.inc", "local.h", "other.cpp", "notes.txt"):
                open(os.path.join(s, n), "w").write("x\n")
            got = sorted(variants.copy_sibling_includes(s, d))
            self.assertEqual(got, ["local.h", "vehicleids.inc"])
            self.assertEqual(sorted(os.listdir(d)), ["local.h", "vehicleids.inc"])

    def test_never_writes_src(self):
        src = open(os.path.join(HERE, "variants.py"), encoding="utf-8").read()
        self.assertNotIn('"src", tu)), f"_variant_', src)


class Scanners(unittest.TestCase):
    def test_gate_all_src_skips_variants(self):
        import gate
        with tempfile.TemporaryDirectory() as root:
            d = os.path.join(root, "src")
            os.makedirs(d)
            bad = "// FUNCTION: 0x00001000\nint f() { return *(int *)((char *)this + 0x1D4); }\n"
            open(os.path.join(d, f"_variant_{dead_pid()}_0.cpp"), "w").write(bad)
            old_root, old_prog = gate.ROOT, gate._progress
            gate.ROOT, gate._progress = root, (lambda: {})
            try:
                err, warn = gate.all_src()
            finally:
                gate.ROOT, gate._progress = old_root, old_prog
            self.assertEqual(err + warn, [])
            open(os.path.join(d, "real.cpp"), "w").write(bad)
            gate.ROOT, gate._progress = root, (lambda: {})
            try:
                err, warn = gate.all_src()
            finally:
                gate.ROOT, gate._progress = old_root, old_prog
            self.assertTrue(any("real.cpp" in e for e in err + warn))

    def test_progress_and_ltcgfull_filter(self):
        for tool in ("progress.py", "ltcgfull.py"):
            src = open(os.path.join(HERE, tool), encoding="utf-8").read()
            m = re.search(r"srcs = .*?glob\.glob\(os\.path\.join\(ROOT, \"src\", \"\*\*\", \"\*\.cpp\"\).*?\n(.*\n){0,3}",
                          src)
            self.assertIsNotNone(m, tool)
            self.assertIn('startswith("_variant_")', m.group(0), tool)

    def test_stagebatch_never_stages(self):
        src = open(os.path.join(HERE, "stagebatch.py"), encoding="utf-8").read()
        body = src[src.index("def changed_paths"):src.index("def tus_of")]
        self.assertIn('startswith("_variant_")', body)


if __name__ == "__main__":
    unittest.main()
