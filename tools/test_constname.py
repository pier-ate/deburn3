"""Tests of tools/constname.py (text side only, no compile): python tools/test_constname.py"""
import unittest
import constname as c

T = """// FUNCTION: 0x00001000
void Before()
{
    x = 9.0f;
}

// FUNCTION: 0x00002000 (0.5f in a note)
// more { text } 7.0f
float F(float a)
{
    // 3.0f in a comment }
    const char *s = "4.0f }";
    float y = a * 0.5f + 1.0f;
    if (y > 1.f) {
        y -= 0.50f;
    }
    return y * 2e1f + v1.0f;
}

// FUNCTION: 0x00003000
void After()
{
}
"""


class Names(unittest.TestCase):
    def body(self, t):
        a, b, e = c.body_span(t, 0x2000)
        return t[a:b], t[b:e]

    def test_span(self):
        head, body = self.body(T)
        self.assertTrue(head.startswith("// FUNCTION: 0x00002000"))
        self.assertTrue(body.startswith("{") and body.endswith("}") and "return" in body)
        self.assertIsNone(c.body_span(T, 0x4000))

    def test_literals(self):
        self.assertEqual(c.literals(self.body(T)[1]), [0.5, 1.0, 20.0])

    def test_first_names(self):
        t = c.rename(T, 0x2000, 2)
        self.assertEqual(t.count("static const float"), 2)
        self.assertIn("a * kNc2000_0 + kNc2000_1", t)
        self.assertIn("y > kNc2000_1", t)
        self.assertIn("y -= kNc2000_0", t)
        self.assertIn("2e1f", t)
        self.assertIn("// 3.0f in a comment }", t)
        self.assertIn('"4.0f }"', t)
        self.assertIn("x = 9.0f", t)
        self.assertLess(t.index("static const float"), t.index("0x00002000"))

    def test_second_names(self):
        t = c.rename(T, 0x2000, 5)
        self.assertEqual(t.count("static const float"), 5)
        self.assertIn("y > kNc2000_1_2", t)
        self.assertIn("y -= kNc2000_0_3", t)
        self.assertIsNone(c.rename(T, 0x2000, 6))

    def test_counts(self):
        self.assertEqual(c.counts(10, [0]), [2, 5, 7, 10])
        self.assertEqual(c.counts(3, [5, 4]), [4, 5])
        self.assertEqual(c.counts(5, []), [1, 2, 3, 4, 5])


if __name__ == "__main__":
    unittest.main()
