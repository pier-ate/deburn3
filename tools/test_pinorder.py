"""Unit tests for tools/pinorder.py's text parts (finding a body, dropping its CONV_* pins). No compile:
python tools/test_pinorder.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pinorder  # noqa: E402

SRC = """void Foo(CCar *car, int n);

void Caller()
{
    Foo(0, 1);
}

int Bar(int x) { CONV_STACK(x); return x; }

void Foo(CCar *car, int n)
{
    CONV_STACK(car);
    CONV_EXPOSE(n);
    if (n) {
        car->x = 1;
    }
}
int after;
"""


class TestBodySpan(unittest.TestCase):
    def test_finds_the_definition_not_the_prototype_or_a_call(self):
        a, b, args = pinorder.body_span(SRC, "Foo")
        self.assertEqual([x.strip() for x in args], ["CCar *car", "int n"])
        self.assertTrue(SRC[a:b].startswith("(CCar *car, int n)\n{\n    CONV_STACK(car);"))
        self.assertTrue(SRC[b:].startswith("\nint after;"))

    def test_no_body(self):
        self.assertIsNone(pinorder.body_span("void Foo(int a);\nvoid B() { Foo(1); }\n", "Foo"))

    def test_whole_names_only(self):
        self.assertIsNone(pinorder.body_span("void MyFoo(int a) { }\n", "Foo"))


class TestUnpin(unittest.TestCase):
    def test_drops_only_this_functions_pins(self):
        t, pins = pinorder.unpin(SRC, "Foo", [])
        self.assertEqual(pins, ["car", "n"])
        self.assertIn("CONV_STACK(x)", t)
        self.assertNotIn("CONV_STACK(car)", t)
        self.assertNotIn("CONV_EXPOSE(n)", t)
        self.assertIn("car->x = 1;", t)

    def test_keep(self):
        t, pins = pinorder.unpin(SRC, "Foo", ["car"])
        self.assertEqual(pins, ["n"])
        self.assertIn("CONV_STACK(car);", t)

    def test_no_body_is_unchanged(self):
        self.assertEqual(pinorder.unpin("int a;\n", "Foo", []), ("int a;\n", []))


if __name__ == "__main__":
    unittest.main()
