"""python tools/test_placerun.py: the parts of tools/placerun.py that need no link (q26x)."""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import placerun as p  # noqa: E402

# ---- the relocation table: one block per page, an even number of entries, all of type HIGHLOW
b = p.relocations([0x2004, 0x1008, 0x1000, 0x1010])
page, size = struct.unpack_from("<II", b)
assert (page, size) == (0x1000, 8 + 2 * 4)
assert struct.unpack_from("<4H", b, 8) == (0x3000, 0x3008, 0x3010, 0)
assert struct.unpack_from("<IIHH", b, size) == (0x2000, 12, 0x3004, 0)
assert len(b) == size + 12 and p.relocations([]) == b""

# ---- how much an instruction reads at an absolute address
w = lambda h: p.read_width(b"\x90\x90\x90\x90" + bytes.fromhex(h), 4 + len(bytes.fromhex(h)))        # noqa: E731
assert w("f30f1005") == 4               # movss xmm0, [m]
assert w("0f2805") == 16                # movaps xmm0, [m]
assert w("0f5705") == 16                # xorps xmm0, [m]
assert w("0f2f05") == 4                 # comiss xmm0, [m]
assert w("d905") == 4 and w("dc0d") == 8 and w("dd05") == 8        # fld / fmul / fld qword
assert w("a1") == 4 and w("8b0d") == 4 and w("8a15") == 1
assert w("0fb705") == 2
assert w("68") is None and w("b8") is None              # push offset, mov eax, offset: takes the address, reads nothing
assert w("8b0485") is None                              # mov eax, [eax*4 + table]
assert w("890d") is None and w("c705") is None          # stores
assert p.read_width(b"\xa1", 1) is None                 # too near the start to tell

# ---- which places bytes get
c = p.Cover([(100, 200), (300, 310)])
assert c.at(150) == p.FREE and c.at(250) == p.FREE and c.runs() == []
c.set(110, 20, 1000)
c.set(130, 5, 7)
c.set(305, 50, 9)                       # not beyond the end
assert c.runs() == [(110, 130, 1000), (130, 135, 7), (305, 310, 9)]

# ---- from a seed on as far as the bytes are equal, through addresses that fit, to new objects behind them
ours = {100 + i: v for i, v in enumerate(b"\1\2\3\4" b"PPPP" b"\5\6\7\x08" b"\xff")}
game = {1100 + i: v for i, v in enumerate(b"\1\2\3\4" b"QQQQ" b"\5\6\7\x09" b"\xff")}
c, asked = p.Cover([(100, 113), (120, 124)]), []


def match(target, at):
    asked.append((target, at))
    return (target, 2000)


ours.update({120 + i: 9 for i in range(4)})
game.update({2000 + i: 9 for i in range(4)})
bad = p.spread(c, {100: 1100}, ours.get, game.get, {104: 120}, lambda v: (100, 113) if v < 120 else (120, 124), match)
assert bad == [] and asked == [(120, 1104)]
assert c.runs() == [(100, 111, 1000), (120, 124, 1880)], c.runs()          # the byte 111 differs: end; the pointer led to 120
# an address that points elsewhere ends the stretch
c = p.Cover([(100, 113)])
p.spread(c, {100: 1100}, ours.get, game.get, {104: 120}, lambda v: (100, 113), lambda t, at: False)
assert c.runs() == [(100, 104, 1000)]
# a seed inside an object that already has another place is reported, not applied
c = p.Cover([(100, 113)])
c.set(100, 13, 500)
assert p.spread(c, {104: 1104}, ours.get, game.get, {}, lambda v: (100, 113), match) == [(104, 1104, 604)]
assert c.runs() == [(100, 113, 500)]


# (q29x) two objects of ours for one of the game's: core/pooldata's g_k3B168C and the literal 1.0f both stand for 0x3B168C, and each gets that place
o2 = dict(zip(range(100, 113), [0, 0, 0x80, 0x3F, 7, 7, 7, 7, 0, 0, 0x80, 0x3F, 7]))
g2 = dict(zip(range(1000, 1004), [0, 0, 0x80, 0x3F]))
c = p.Cover([(100, 113)])
assert p.spread(c, {100: 1000, 108: 1000}, o2.get, lambda g: g2.get(g, 9), {}, lambda v: (100, 113), match) == []
assert c.runs() == [(100, 104, 900), (108, 112, 892)], c.runs()


# ---- the code against the names
class Fake:
    val = {}
    overrule, edge, same_constant, same_number = p.Step.overrule, p.Step.edge, p.Step.same_constant, p.Step.same_number
    to_game, whole, standin = p.Step.to_game, (), {150: 5000}
    areas = {".rdata": (100, 200)}

    def __init__(self, ours=None, game=None):
        self.cover, self.o, self.g = p.Cover([(100, 200)]), ours or {}, game or {}

    def our_byte(self, a):
        return self.o.get(a, 0)

    def game_byte(self, g):
        return self.g.get(g, 0)


f = Fake()
f.cover.set(100, 8, 900)                # two statics that the order of the start-up code paired crosswise
f.cover.set(108, 8, 900)
out = f.overrule([(100, 108, 1000, "a"), (108, 116, 1008, "b")], {100: 1008, 108: 1000})
assert out == [(100, 108, 1000, 1008, "a"), (108, 116, 1008, 1000, "b")], out
assert f.cover.runs() == [(100, 108, 908), (108, 116, 892)]
f = Fake()                              # the end of the object in front is no witness for the object that begins there (q27x)
f.cover.set(100, 8, 900)
f.cover.set(108, 8, 1000)
assert f.overrule([(100, 108, 1000, "a"), (108, 116, 1108, "b")], {108: 1008}) == [] and f.cover.at(108) == 1000
f = Fake({100: 1}, {1000: 1, 1050: 2})  # nor does an object go where the game has another value
f.cover.set(100, 4, 900)
assert f.overrule([(100, 104, 1000, "a")], {100: 1050}) == [] and f.cover.at(100) == 900
R = p.RDATA[0]                          # (q38x) two constants of one value, and the code reads the other one of them: they change places
for there, read, swapped in ((7, {}, True), (7, {160: R + 50}, False), (0, {}, False)):         # not when code reads that one too, or the values differ
    f = Fake({k: 7 for k in range(100, 164)}, {R + k: 7 if k >= 50 else there for k in range(60)})
    f.cover.set(100, 4, R - 100)
    f.cover.set(160, 4, R + 50 - 160)
    assert len(f.overrule([(100, 104, R, "a")], dict(read, **{}) | {100: R + 50})) == 1 and f.cover.at(100) == R + 50 - 100
    assert (f.cover.at(160) == R - 160) is swapped
assert f.to_game(100) == R + 50 and f.to_game(150) == 5000 and f.to_game(151) is None      # a stand-in (the fonts): only its address is known
f = Fake()                              # (q29x) a loop's end one field behind the table, though the neighbour begins there; a table's base less an offset
f.cover.set(100, 8, 900)
f.cover.set(108, 8, 1000)
assert f.edge(108, 1008) and f.edge(112, 1012) and f.edge(116, 1016) and not f.edge(108, 1012) and not f.edge(112, 1112 + 4)
f.cover.set(180, 8, 900)
assert f.edge(140, 1040) and not f.edge(141, 1040)
f = Fake()                              # a large element behind the end (0x2023E3): only without a value in the file, and not further than the block is long
f.cover = p.Cover([(0, 0x2000)])
for g0, far, there in ((p.RAW_END, 0x500, True), (p.RAW_END, 0x601, False), (0x3C8000, 0x500, False)):
    f.cover.set(0, 0x600, g0)
    assert f.edge(0x600 + far, g0 + 0x600 + far) is there
f = Fake()                              # as many for the name as against it: the name stays
f.cover.set(100, 8, 900)
assert f.overrule([(100, 108, 1000, "a")], {100: 1000, 104: 1004, 106: 1050}) == []

# ---- where an object ends: the map only says where the next name begins
f = Fake({100: 1, 104: 2, 112: 7, 116: 9}, {1000: 1, 1004: 2, 1012: 8, 1016: 9})
f.extent = p.Step.extent.__get__(f)
assert f.extent(100, 120, 1000, []) == 108              # 12 differs; the zeros at 8 belong to what stands there
assert f.extent(100, 120, 1000, [108]) == 112           # .. unless an instruction reads them as part of the object
assert f.extent(100, 120, 1000, [112]) == 120           # read by the code at the same distance: ours, with a wrong value; equal behind it
assert f.extent(100, 108, 1000, []) == 108              # never beyond the next name

# ---- equal stretches in order
F, one = [0, 0, 0, 0], [5, 0, 0, 0, 0, 5, 0, 0, 0, 0, 5, 0]             # three axis vectors
w = lambda s: [0.05 if not k else 1.0 for k in s]                       # noqa: E731
assert p.align(one, one, w(one)) == [(0, 0, 12)]
assert p.align([], one, []) == [] and p.align([1, 2], [3, 4], [1, 1]) == []
a, b = [1, 2, 3, 4] + one + [7, 8, 9, 6], [1, 2, 3, 4, 11, 12, 13] + one + [21] + [7, 8, 9, 6]
assert p.align(a, b, w(a)) == [(0, 0, 4), (4, 7, 12), (16, 20, 4)]      # what only the game has is left out
assert p.align(b, a, w(b)) == [(0, 0, 4), (7, 4, 12), (20, 16, 4)]
assert p.align([1, 2], [9, 1, 2], [1, 1]) == []                         # too short to say anything
assert p.align([1, 2, 3, 4], [4, 3, 2, 1] * 3, w([1, 2, 3, 4])) == []   # another order

# ---- data without names between two objects in place, and the rest when a block has moved
lo = 0x3F7CA0


class Gaps(Fake):
    areas = {".data": (0x1000, 0x1400)}
    fill_gaps, pair_words, grow, in_areas = p.Step.fill_gaps, p.Step.pair_words, p.Step.grow, p.Step.in_areas

    def __init__(self, ours, game):
        self.cover, self.b, self.g, self.val = p.Cover([(0x1000, 0x1400)]), ours + bytes(0x400 - len(ours)), game, {}

    def our_byte(self, a):
        return self.b[a - 0x1000]

    def game_byte(self, g):
        return self.g[g - lo] if 0 <= g - lo < len(self.g) else 1

    def orig(self, n):
        return bytes(lo - p.AREAS[".data"][0]) + self.g

    def zero_from(self, n):
        return 0x400


unit = struct.pack("<12f", 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0)
A, B, C = bytes([1]) * 64, bytes([2]) * 32, bytes([3]) * 32
ours, game = A + unit * 2 + B + unit + C, A + b"\7" * 16 + unit * 2 + B + unit * 2 + C
f = Gaps(ours, game + bytes(64))
at = lambda k: 0x1000 + k                                               # noqa: E731
for part in (A, B, C):
    f.cover.set(at(ours.index(part)), len(part), lo + game.index(part) - at(ours.index(part)))
assert f.fill_gaps(lo, lo + len(game)) == 3 * 48
assert f.cover.at(at(64)) == lo + 80 - at(64) and all(f.cover.at(at(k)) != p.FREE for k in range(len(ours)))
# the block B stands behind everything else in ours: both halves find their place all the same
ours = A + unit * 2 + unit + C + B
f = Gaps(ours, game + bytes(64))
for part in (A, B, C):
    f.cover.set(at(ours.index(part)), len(part), lo + game.index(part) - at(ours.index(part)))
assert f.fill_gaps(lo, lo + len(game)) == 3 * 48
got = {f.cover.at(at(k)) + at(k) - lo for k in range(64, 64 + 144)}
assert len(got) == 144 and all(game[k] == ours[64 + i] for i, k in enumerate(sorted(got)))
# zeros next to a placed object that nothing else claims go with it, up to the first byte that differs
f = Gaps(b"\1" * 8 + bytes(8) + b"\5", b"\1" * 8 + bytes(12))
f.cover.set(0x1000, 8, lo - 0x1000)
assert f.grow() == 8 and f.cover.at(0x100F) == lo - 0x1000 and f.cover.at(0x1010) == p.FREE

# ---- one constant, two addresses
R = p.RDATA[0]
code = bytes.fromhex("90909090f30f1005") + bytes(4)
f = Fake({100 + i: v for i, v in enumerate(b"\0\0\x80\x3f")}, {R + 8 + i: v for i, v in enumerate(b"\0\0\x80\x3f")})
assert f.same_constant(code, 8, 100, R + 8)
assert not f.same_constant(code, 8, 100, R + 12)                    # another value
assert not f.same_constant(b"\x90\x90\x90\x90\x68" + bytes(4), 5, 100, R + 8)       # the address itself is used
f.val = {98: 0}
assert not f.same_constant(code, 8, 100, R + 8)                     # an address field reaches into it: no constant

assert p.lis([1, 5, 2, 3, 9, 4]) == 4
assert all(a[2] == b[1] for a, b in zip(p.BLOCKS, p.BLOCKS[1:]) if a[0] != "P float pool")      # the blocks leave no gap
print("test_placerun: ok")
