"""harness.find_targets(): every `// FUNCTION:` line of the source is a target. A line that is skipped is a function nobody checks.

  python tools/test_findtargets.py
"""
import glob
import os
import re
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def targets(text):
    with tempfile.TemporaryDirectory() as d:
        p = os.path.join(d, "case.cpp")
        with open(p, "w", encoding="utf-8") as f:
            f.write(text)
        return harness.find_targets([p])


assert targets("// FUNCTION: 0x00012340\n// Says something.\nint Foo(int a)\n{\n}\n") == [("0x00012340", "?Foo@@")]
assert targets("// FUNCTION: 0x00012340 ?Bar@CFoo@@\nvoid CFoo::Bar()\n{\n}\n") == [("0x00012340", "?Bar@CFoo@@")]
# the body stands at the end of the file: no declaration below the line, with and without a bracket in the comment
for comment in ("// The body is at the end.", "// The body (it is long) is at the end."):
    text = f"// FUNCTION: 0x00012340 ?Bar@CFoo@@\n{comment}\n\nextern CThing g_thing;  // 0x00456780\n\n// FUNCTION: 0x00012380\nint Foo(int a)\n{{\n}}\n"
    assert targets(text) == [("0x00012340", "?Bar@CFoo@@"), ("0x00012380", "?Foo@@")], comment
try:
    targets("// FUNCTION: 0x00012340\n// No symbol.\nextern CThing g_thing;\n")
except SystemExit as e:
    assert "explicit symbol" in str(e)
else:
    raise AssertionError("an annotation without symbol and declaration must stop the tool")

count = 0
for path in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
    with open(path, encoding="utf-8", errors="replace") as f:
        lines = [v.lower() for v in re.findall(r"^\s*//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)", f.read(), re.M)]
    found = [v.lower() for v, _ in harness.find_targets([path])]
    assert not set(lines) - set(found), (path, sorted(set(lines) - set(found)))
    count += len(lines)
print(f"test_findtargets: ok, {count} annotations")
