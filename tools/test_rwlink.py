"""Tests of tools/rwlink.py: python tools/test_rwlink.py [--link]      (needs orig/default.xbe and the XDK; about 10 s, with --link 20 s)"""
import os
import struct
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rwlink  # noqa: E402
import rwmatch  # noqa: E402
from coff import Coff  # noqa: E402

OUT = os.path.join(rwlink.ROOT, "build", "rwlink", "test")
STATE = {}


def placed(name):
    if name not in STATE:
        STATE[name] = rwlink.load([name], OUT)[0]
    return STATE[name]


def variant(name, *changes):
    """a finished file with some text changed, checked like a file of src/renderware"""
    with open(rwmatch.sources([name])[0], encoding="utf-8") as f:
        text = f.read()
    for old, new in changes:
        assert old in text, old
        text = text.replace(old, new, 1)
    os.makedirs(OUT, exist_ok=True)
    src = os.path.join(OUT, "v_" + os.path.basename(name) + ".c")
    with open(src, "w", encoding="utf-8") as f:
        f.write(text)
    f = rwmatch.File(src, rwmatch.Names(), out=src[:-2] + ".obj")
    f.path = src[:-2] + ".obj"
    p = rwlink.Placed(f, {})
    if p.obj is not None:
        rwlink.references_into(p)
    return p


def kinds(p):
    return {k for k, _t in p.problems}


class Layout(unittest.TestCase):
    def test_finished_file_stands_where_the_game_has_it(self):
        p = placed("baraster")
        self.assertEqual(p.problems, [])
        self.assertEqual(p.runs, {".text": (0x1DE6D0, 0x1DEA10), ".rdata": (0x36C818, 0x36C855), ".data": (0x3C0B08, 0x3C0B28), ".bss": (0x41AB5C, 0x41AB88)})
        self.assertEqual(p.symbol_at(0x3C0B08 + 4), ("_rasterTKList", 4))
        self.assertEqual(p.symbol_at(0x41AB5C), (None, 0))              # a static has no name for the linker
        self.assertTrue(p.inside_code(0x1DE6D1))

    def test_constants_of_other_objects_and_folded_functions_are_apart(self):
        p = placed("balight")
        self.assertIn(0x3B168C, p.shared())                             # 1.0f: the game's code generation has it
        self.assertEqual(p.shared()[0x3B168C], (4, "__real@3f800000"))
        self.assertEqual(p.symbol_at(0x36D688), ("__real@40490fda", 0))
        self.assertEqual(placed("batkreg").folded(), {0x2087B0: 5})     # three times `return first argument`

    def test_wrong_bytes_and_wrong_order_are_found(self):
        line = "static RwInt32 rasterFreeListBlockSize = 128;\n"
        self.assertEqual(kinds(variant("src/baraster", ("src/baraster.c#1", "src/Baraster.c#1"))), {"VALUE"})
        self.assertEqual(kinds(variant("src/baraster", (line, line.replace("128", "64")))), {"VALUE"})
        self.assertIn("PLACE", kinds(variant("src/baraster", (line, "static RwInt32 extra = 7;\n" + line), ("return raster;", "extra++; return raster;"))))
        self.assertIn("PLACE", kinds(variant("src/baraster", (line, ""), ("static RwInt32 rasterFreeListPreallocBlocks = 1;\n",
                                                                          "static RwInt32 rasterFreeListPreallocBlocks = 1;\n" + line))))

    def test_two_equal_functions_of_one_object(self):
        p = placed("rwaxboxwave")                                       # XboxWaveFree and XboxWaveFreeBlock are both 0x20E280
        self.assertEqual(p.problems, [])
        self.assertEqual(list(p.at.values()).count(0x20E280), 2)
        self.assertEqual(p.folded(), {})                                # the linker folds them, no other object is asked

    def test_missing_function_of_the_map(self):
        p = placed("baraster")
        q = rwlink.Placed(p.f, {0x1DE6D0: p.rel, 0x1DEFFF: p.rel})
        self.assertEqual([k for k, _t in q.problems], ["FUNCTION"])

    def test_public_static_copy(self):
        p = placed("bamemory")
        i = next(i for i, a in p.at.items() if a == 0x1E0DC0)
        self.assertIn(i, p.exported)                                    # RenderWare Audio uses it at 0x1FEE7B
        q = rwmatch.Obj(p.linkable())
        self.assertEqual([y["cls"] for y in q.syms.values() if y["name"] == "_HRealloc"], [2])
        self.assertEqual([y["cls"] for y in p.obj.syms.values() if y["name"] == "_HRealloc"], [3])


class Plan(unittest.TestCase):
    def test_pieces_leave_exactly_the_holes(self):
        x = rwmatch.game()
        plan = rwlink.Plan([placed("baraster"), placed("balight")])
        self.assertEqual([p.rel for p in plan.files], ["src/baraster.c", "world/balight.c"])
        self.assertEqual(plan.order_errors(), [])
        rows = rwlink.pieces_of(x, plan, 0x36BA10)
        text = sorted((u, v, k) for k, _s, u, v, g, _c in rows if g == ".text")
        self.assertEqual([(v, k) for _u, v, k in text][:2], [(0x1DE6D0, 0), (0x1F0AB0, 1)])
        self.assertEqual(text[1][0], 0x1DEA10)
        last = [r for r in rows if r[4] == ".rdata$z"]
        self.assertTrue(last and all(r[0] == 0 for r in last))          # the game's own constants are the first copies, and stand last
        self.assertTrue(any(c == ("__real@3f800000", "shared") for *_r, c in rows))

    def test_repeated_function(self):
        p = placed("resmem")
        out, names = rwlink.multiplied(p.path, os.path.join(OUT, "many.obj"), {"__rwResHeapClose"}, 3)
        a, b = rwmatch.Obj(p.path), rwmatch.Obj(out)
        self.assertEqual(len(b.secs), len(a.secs) + 3)
        self.assertEqual(names, ["_fold%d__rwResHeapClose" % k for k in range(3)])
        for n, y in a.functions.items():                                # nothing else has changed
            u, v = a.part(y), b.part(b.functions[n])
            self.assertEqual(u[0], v[0])
            self.assertEqual({o: (s["name"], t) for o, (s, t) in u[1].items()}, {o: (s["name"], t) for o, (s, t) in v[1].items()})
        for n in names:
            self.assertEqual(b.part(b.functions[n])[0], a.part(a.functions["__rwResHeapClose"])[0])

    def test_a_name_the_game_gives_to_another_address(self):
        p = rwlink.load(["badevice"], os.path.join(OUT, "names"))[0]
        at = p.public()["_RwEngineOpen"]
        self.assertEqual(rwlink.other_names([p], [(at, "RwEngineOpen"), (0x1DD490, "RwEngineOpen")]), {})
        names = rwlink.other_names([p], [(0x1DD490, "RwEngineOpen")])
        self.assertEqual(names, {"_RwEngineOpen": "_RwEngineOpen__%08x" % at})
        before, public = p.obj, p.public()
        p.rename(names)
        self.assertEqual(p.public(), {names.get(n, n): va for n, va in public.items()})
        for n, y in before.functions.items():                           # nothing else has changed
            u, v = before.part(y), p.obj.part(p.obj.functions[names.get(n, n)])
            self.assertEqual(u[0], v[0])
            self.assertEqual({o: (names.get(s["name"], s["name"]), t) for o, (s, t) in u[1].items()}, {o: (s["name"], t) for o, (s, t) in v[1].items()})

    def test_users_of_a_folded_function_get_the_games(self):
        p = rwlink.load(["bamemory"], os.path.join(OUT, "names"))[0]
        self.assertEqual(p.folded(), {0x1FEDE0: 14})                    # malloc with a hint: RenderWare Audio's equal function was kept, and it has a relocation
        old = {p.obj.secs[i - 1]["name"] and y["name"] for i, va in p.apart.items() if va == 0x1FEDE0 for y in p.members(i)}
        before = p.obj
        p.redirect({0x1FEDE0: "_other"})
        name = lambda s: "_other" if s["name"] in old else s["name"]
        used = 0
        for a, b in zip(before.secs, p.obj.secs):
            self.assertEqual(a["body"], b["body"])
            self.assertEqual({o: (name(s), t) for o, (s, t) in a["relocs"].items()}, {o: (s["name"], t) for o, (s, t) in b["relocs"].items()})
            used += sum(s["name"] == "_other" and s["sec"] == 0 for s, _t in b["relocs"].values())
        self.assertTrue(used)

    def test_a_function_nothing_refers_to_is_kept(self):
        self.assertEqual(rwlink.Plan([placed("rwathread")]).unused(), ["__rwaThreadInitialize"])
        self.assertEqual(rwlink.Plan([placed("baraster")]).unused(), [])

    def test_audio_files_have_their_own_map(self):
        p = placed("rwavolume")
        self.assertEqual(p.problems, [])
        self.assertTrue(p.audio and p.table)
        self.assertNotIn(".rdata", p.runs)                              # 2000.0f is the game's (0x3B1740), so the file has no part of .rdata
        self.assertIn(0x3B1740, p.shared())

    def test_folding_needs_the_compilers_checksum(self):
        c = Coff()
        c.section(".text", b"\xc3", Coff.CODE, comdat=1)
        c.sections[-1]["checksum"] = 0x12345678
        path = os.path.join(OUT, "sum.obj")
        os.makedirs(OUT, exist_ok=True)
        c.write(path)
        self.assertIn(struct.pack("<I", 0x12345678), open(path, "rb").read())


class Final(unittest.TestCase):
    """the part finallink.py --own-rw uses, with four files instead of all"""

    @classmethod
    def setUpClass(cls):
        load, files = rwlink.load, [placed(n) for n in ("baraster", "balight", "resmem", "batkbin")]
        rwlink.load = lambda filters=(), out=OUT: files
        try:
            cls.part = rwlink.FinalPart(rwmatch.game(), OUT)
        finally:
            rwlink.load = load

    def regions(self):
        text = dict(sec=".text", chars=Coff.CODE, align=16)
        return [dict(text, name="code_1d7040", start=0x1D7040, end=0x1E8760), dict(text, name="code_1e8760", start=0x1E8760, end=0x1E8766, fold=True),
                dict(text, name="code_1e8770", start=0x1E8770, end=0x20F9AE), dict(text, name="code_24d5a0", start=0x24D5A0, end=0x24DAD2),
                dict(name="libd_36c38c", sec=".rdata", start=0x36C38C, end=0x36D6B8, align=4, chars=Coff.RDATA),
                dict(name="libd_36d6b8", sec=".rdata", start=0x36D6B8, end=0x36D6BC, align=4, chars=Coff.RDATA, comdat=2, label="__real@3fc90fdb"),
                dict(name="libd_36d6bc", sec=".rdata", start=0x36D6BC, end=0x36EDD8, align=4, chars=Coff.RDATA)]

    def test_the_copy_is_cut(self):
        rows = [(r["name"], r["start"], r["end"]) for r in self.part.cut(self.regions())]
        self.assertEqual(rows[:3], [("code_1d7040", 0x1D7040, 0x1DE6D0), ("code_1dea10", 0x1DEA10, 0x1E86B0), ("code_1e8880", 0x1E8880, 0x1F0AB0)])
        self.assertIn(("code_24d5e0", 0x24D5E0, 0x24DAD2), rows)
        self.assertEqual([r for r in rows if r[0].startswith("libd")][-2:], [("libd_36d1ac", 0x36D1AC, 0x36D64C), ("libd_36d6c0", 0x36D6C0, 0x36EDD8)])

    def test_members_are_loaded_in_the_games_order(self):
        regions = self.part.cut(self.regions())
        names = self.part.order(regions, lambda v: "_d_%08x" % v)
        self.assertEqual((names[0], names[-1]), ("_b3_rw_second", "_b3_rw_folds"))
        want = ["_d_001d7040", "_RwRasterUnlock", "_d_001dea10", "_d_001e8880", "_RpLightGetConeAngle"]
        self.assertEqual([n for n in names if n in want], want)
        self.assertEqual(self.part.names(regions, lambda v: "_d_%08x" % v, True), ["__rwPluginRegistryAddPluginStream", "_d_0024d5e0"])

    def test_repeated_functions_are_choices_of_the_linker(self):
        self.part.repeat_folds([0x1E8760, 0x1F30D0])                    # the second one lies in a part that stays a copy
        (group, name, win, _others), = self.part.choices()
        self.assertEqual((group, name, len(win)), (".text", "__rwResHeapClose 0x1E8760", 1 + rwlink.FOLD_COPIES))
        self.assertEqual(len(self.part.repeat), rwlink.FOLD_COPIES)

    def test_references_into_an_object(self):
        rows = {n: (va, size) for va, size, n in self.part.data_names()}
        self.assertEqual(rows["_rasterTKList"], (0x3C0B08, 0x20))       # the statics behind it belong to it
        self.assertEqual(rows["_RwRasterUnlock"], (0x1DE6D0, 1))
        self.assertTrue(self.part.no_address(0x1DE6D4))
        self.assertFalse(self.part.no_address(0x1DE6D0))


class Link(unittest.TestCase):
    @unittest.skipUnless("--link" in sys.argv, "--link")
    def test_two_files_give_the_original(self):
        good = [placed("baraster"), placed("batkreg")]
        rwlink.agree(good)
        self.assertTrue(rwlink.build(good, OUT))


if __name__ == "__main__":
    unittest.main(argv=[a for a in sys.argv if a != "--link"])
