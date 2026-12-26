"""python tools/test_imagestatus.py: how tools/imagestatus.py counts a link with our own data (q26x). No link and no game file needed."""
import os
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import imagestatus  # noqa: E402


class Image:
    """an XBE with one section"""

    def __init__(self, name, va, body):
        self.s, self.body = dict(name=name, va=va, vsize=len(body), rsize=len(body)), bytes(body)

    def section(self, name):
        assert name == self.s["name"]
        return self.s

    def read_va(self, va, n):
        i = va - self.s["va"]
        if not 0 <= i < len(self.body):
            raise ValueError(va)
        return self.body[i:i + n]


def counts(k, default_part="Library data", default_state="copied"):
    into = {}
    k.count(default_part, default_state, into)
    return into


VA = 0x3830E0 - 64                      # 64 bytes of the libraries' part, 192 of the game's own
game = bytes(range(256))
o = Image(".rdata", VA, game)

with tempfile.TemporaryDirectory() as d:
    assert imagestatus.read_places(d) is None               # a link without the step is counted the old way
    assert imagestatus.redirected(d) == []
    with open(os.path.join(d, "data_places.csv"), "w") as f:
        f.write("first,end,state,object\n")
        for a, b, state in [(0, 32, "library"), (32, 48, "copied"), (48, 64, "tool"), (64, 96, "linker"), (96, 160, "tool"), (160, 200, "copied"), (200, 208, "zero"),
                            (208, 224, "wrong")]:
            f.write("0x%06X,0x%06X,%s,x\n" % (VA + a, VA + b, state))
    with open(os.path.join(d, "equal_constants.tsv"), "w") as f:
        f.write("site\tours\tplaced\tgame\n0x012345\t0x1\t0x2\t0x3\n")
    places = imagestatus.read_places(d)
    assert imagestatus.redirected(d) == [0x12345]

# the finished file is equal: ours is done, a copy never is, although its bytes are equal, too
k, moved = imagestatus.placed(o, Image(".rdata", VA, game), places, ".rdata")
c = counts(k)
assert c["Game data"] == {"done": 16 + 32 + 64, "copied": 40 + 32, "other": 8, "wrong": 16}, c
assert c["Library data"] == {"libdone": 32, "copied": 16}, c
assert moved == 16 + 64
assert sum(sum(v.values()) for v in c.values()) == len(game)        # each byte once

# a byte that is not equal in the finished file does not count, whatever the step wrote down
bad = bytearray(game)
bad[70] ^= 1                            # "linker"
bad[100] ^= 1                           # "tool"
bad[3] ^= 1                             # "library"
bad[170] ^= 1                           # "copied" stays a copy
k, moved = imagestatus.placed(o, Image(".rdata", VA, bad), places, ".rdata")
c = counts(k)
assert c["Game data"] == {"done": 110, "copied": 72, "other": 8, "wrong": 18}, c
assert c["Library data"] == {"libdone": 31, "copied": 16, "wrong": 1}, c
assert moved == 79

# no word about a stretch: it is a copy
k, moved = imagestatus.placed(o, Image(".rdata", VA, game), [], ".rdata")
assert counts(k) == {"Library data": {"copied": 64}, "Game data": {"copied": 192}} and moved == 0

# the old recipe: a row's word "another value" ends where the game names the next object (q27x), a static's size says nothing
named = [0x100, 0x120, 0x140]
assert imagestatus.verdict_end(named, "global", 0x100, 0x180) == 0x120
assert imagestatus.verdict_end(named, "global", 0x100, 0x110) == 0x110      # its own size, when that is smaller
assert imagestatus.verdict_end(named, "global", 0x150, 0x180) == 0x180      # nothing named behind it
assert imagestatus.verdict_end(named, "static", 0x100, 0x180) == 0x100
assert imagestatus.verdict_end(named, "string", 0x100, 0x130) == 0x130      # a string or a vtable knows its size

# (q29x) the functions of the final file count whatever finaldiff.py calls their harness status
assert imagestatus.function_states({"not decompiled": {"identical": 4255, "masked-equal": 2}}) == {"identical": 4255, "masked-equal": 2}
assert imagestatus.function_states({"MATCH": {"identical": 5, "differs": 1}, "NONMATCHING": {"identical": 2}, "": {}}) == {"identical": 7, "differs": 1}

# library code and the EA SDK: the same comparison, another name for what is equal
m = bytearray(b"\x90" * 64)
x = Image(".text", 0x1000, m)
m[9] = 0
for state in ("libdone", "done"):
    k = imagestatus.Marks(0x1000, 64)
    imagestatus.compare(k, x, Image(".text", 0x1000, m), 0x1000, 0x1040, "EA online SDK", state)
    assert counts(k) == {"EA online SDK": {state: 62, "todo": 2}}, counts(k)
print("test_imagestatus: ok")
