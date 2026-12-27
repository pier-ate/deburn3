"""Unit tests for tools/progress.py's harness-output parser (esc575 broken-build guard): python tools/test_progress.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import progress  # noqa: E402

CLEAN = ("flags: /O2\n"
         "  0x000116a0 ??4CVec4@@QAE?AU0@ABU0@@Z: MATCH\n"
         "  0x000116e0 _Foo: differs\n"
         "1/2 matched\n")


class TestParseHarness(unittest.TestCase):
    def test_clean_build(self):
        res, err, data = progress.parse_harness(CLEAN, "", 1)
        self.assertIsNone(err)
        self.assertEqual(res, {0x116A0: "MATCH", 0x116E0: "differs"})
        self.assertEqual(data, {})

    def test_symbol_not_found_counts_as_a_result(self):
        out = "  0x00011000 _Gone: symbol not found\n  0x00011010 _X: MATCH\n1/2 matched\n"
        res, err, _ = progress.parse_harness(out, "", 1)
        self.assertIsNone(err)
        self.assertEqual(res[0x11000], "symbol not found")

    def test_nothing_printed_is_an_error(self):
        res, err, _ = progress.parse_harness("", "", 3221225786)
        self.assertEqual(res, {})
        self.assertIn("killed", err)

    def test_compile_error_is_an_error(self):
        _, err, _ = progress.parse_harness("", "x.cpp(12): error C2065: 'g' : undeclared identifier\n", 1)
        self.assertIn("C2065", err)

    def test_traceback_after_partial_results_is_an_error(self):
        # esc572: datacheck's import failed at the first MATCH, after one "differs" line: cached as 0/1 until --force
        out = "flags: /O2\n  0x000116e0 _Foo: differs\n"
        tb = "Traceback (most recent call last):\n  ...\nModuleNotFoundError: No module named 'predict'\n"
        res, err, _ = progress.parse_harness(out, tb, 1)
        self.assertEqual(res, {0x116E0: "differs"})     # kept for the report, but flagged
        self.assertIn("did not finish", err)
        self.assertIn("predict", err)

    def test_fewer_status_lines_than_targets_is_an_error(self):
        out = "  0x000116e0 _Foo: differs\n0/2 matched\n"
        _, err, _ = progress.parse_harness(out, "", 1)
        self.assertIn("1 of 2", err)

    def test_duplicate_va_targets_are_not_short(self):
        out = "  0x000116e0 _Foo: MATCH\n  0x000116e0 _Foo2: MATCH\n2/2 matched\n"
        res, err, _ = progress.parse_harness(out, "", 0)
        self.assertIsNone(err)
        self.assertEqual(len(res), 1)

    def test_data_findings(self):
        out = CLEAN.replace("1/2 matched", "  0x000116a0 DATA? sym g_x vs g_y\n1/2 matched")
        _, err, data = progress.parse_harness(out, "", 1)
        self.assertIsNone(err)
        self.assertEqual(data, {"0x000116a0": ["sym g_x vs g_y"]})


class TestDllStamp(unittest.TestCase):
    def test_another_build_changes_it(self):
        import tempfile
        with tempfile.TemporaryDirectory() as d:
            self.assertIsNone(progress.dll_stamp("race\\playerflow.cpp", d))
            p = os.path.join(d, "build", "harness", "src__race__playerflow")
            os.makedirs(p)
            with open(os.path.join(p, "case.dll"), "wb") as f:
                f.write(b"abc")
            a = progress.dll_stamp("race\\playerflow.cpp", d)
            os.utime(os.path.join(p, "case.dll"), (1, 1))
            self.assertEqual(a[0], 3)
            self.assertNotEqual(a, progress.dll_stamp("race/playerflow.cpp", d))


if __name__ == "__main__":
    unittest.main()
