"""Unit tests for tools/relink.py's pure parts (t2) and ebxhunt.py's link-order handling. No link, no compile:
python tools/test_relink.py"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import relink  # noqa: E402

RSP = ['"D:\\x\\obj\\race__replaycamerastate.obj"',
       '"D:\\x\\obj\\world__entitymgr.obj"',
       '"D:\\x\\obj\\world__firesparks.obj"',
       '"D:\\x\\support.lib"',
       '"d3d8ltcg.lib"',
       '"D:\\x\\nativerefs.obj"',
       "/EXPORT:foo,DATA"]


class TestKeys(unittest.TestCase):
    def test_obj_key_forms(self):
        for spec in ("world__entitymgr", "world__entitymgr.obj", "D:/a/b/world__entitymgr.obj", "world/entitymgr",
                     "src/world/entitymgr.cpp", "src\\world\\entitymgr.cpp", "World__EntityMgr.OBJ"):
            self.assertEqual(relink.obj_key(spec), "world__entitymgr", spec)

    def test_absolute_src_path(self):
        self.assertEqual(relink.obj_key("D:/r/src/race/replaycamerastate.cpp", "D:\\r"), "race__replaycamerastate")

    def test_parse_edit(self):
        self.assertEqual(relink.parse_edit("replace", "src/a/b.cpp=a__b"), ("replace", "src/a/b.cpp", "a__b"))
        self.assertEqual(relink.parse_edit("add", "build/x.cpp@a__b"), ("add", "build/x.cpp", "a__b"))
        for bad in ("nosep", "=x", "x="):
            with self.assertRaises(ValueError):
                relink.parse_edit("replace", bad)


class TestLinkOk(unittest.TestCase):
    def test_fatal_error_is_a_failure_although_the_dll_exists(self):
        self.assertFalse(relink.link_ok(True, "LINK : fatal error LNK1000: Internal error during BuildImage\n"))
        self.assertFalse(relink.link_ok(True, "\n  Version 7.10\n LNK1000: Internal error\n"))
        self.assertFalse(relink.link_ok(False, ""))

    def test_unresolved_warnings_are_fine(self):
        self.assertTrue(relink.link_ok(True, "a.obj : error LNK2001: unresolved external symbol _x\n"
                                             "game.dll : warning LNK4088: image being generated due to /FORCE\n"))


class TestEdits(unittest.TestCase):
    def test_replace_keeps_place(self):
        out = relink.apply_edits(RSP, [("replace", "N.obj", "world/entitymgr")])
        self.assertEqual(out[1], '"N.obj"')
        self.assertEqual(out[:1] + out[2:], RSP[:1] + RSP[2:])

    def test_add_after_in_given_order(self):
        out = relink.apply_edits(RSP, [("add", "A.obj", "race__replaycamerastate"), ("add", "B.obj", "race__replaycamerastate.obj"),
                                       ("add", "C.obj", "world__firesparks")])
        self.assertEqual(out[:4], [RSP[0], '"A.obj"', '"B.obj"', RSP[1]])
        self.assertEqual(out[4:6], [RSP[2], '"C.obj"'])
        self.assertEqual(len(out), len(RSP) + 3)

    def test_add_after_replaced_object_uses_original_name(self):
        out = relink.apply_edits(RSP, [("replace", "R.obj", "world__entitymgr"), ("add", "A.obj", "world__entitymgr")])
        self.assertEqual(out[1:3], ['"R.obj"', '"A.obj"'])

    def test_unknown_and_non_object_refs(self):
        with self.assertRaises(LookupError):
            relink.apply_edits(RSP, [("replace", "N.obj", "no__such")])
        with self.assertRaises(LookupError):          # a library is not an object
            relink.apply_edits(RSP, [("add", "N.obj", "support")])
        with self.assertRaises(LookupError):
            relink.apply_edits(RSP, [("replace", "N.obj", "race__replaycamerastate"), ("replace", "M.obj", "race__replaycamerastate")])

    def test_duplicate_reference_is_ambiguous(self):
        with self.assertRaises(LookupError):
            relink.apply_edits(RSP + ['"E:\\y\\race__replaycamerastate.obj"'], [("add", "A.obj", "race__replaycamerastate")])


class TestDataExports(unittest.TestCase):
    """(b7x) the /EXPORTs a full run would add for data that new objects define"""

    def test_defined_names_only(self):
        with tempfile.TemporaryDirectory() as d:
            src, obj = os.path.join(d, "x.cpp"), os.path.join(d, "x.obj")
            with open(src, "w") as f:
                f.write("extern int g_used;                       // 0x00000010\n"
                        "int g_a;                                 // 0x00000020\n"
                        "extern const float g_c[2] = { 1, 2 };    // 0x00000030\n"
                        "float g_b[2];                            // 0x00000040\n"
                        "int g_have;                              // 0x00000050\n")
            with open(obj, "wb") as f:
                f.write(b"\0?g_used@@3HA\0?g_a@@3HA\0\1?g_c@@3QBMB\0?g_b@@3PAMA\0?g_have@@3HA\0")
            seen = []

            def decide(vas):
                seen.extend(sorted(vas))
                return {0x20, 0x40, 0x50}
            out = relink.data_exports([(src, obj)], RSP + ["/EXPORT:?g_have@@3HA,DATA"], decide)
            self.assertEqual(seen, [0x20, 0x30, 0x40, 0x50])
            self.assertEqual(out, ["/EXPORT:?g_a@@3HA,DATA", "/EXPORT:?g_b@@3PAMA,DATA"])


class TestOrder(unittest.TestCase):
    def test_rsp_object_order(self):
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "link.rsp")
            with open(p, "w") as f:
                f.write("\n".join(RSP) + "\n")
            self.assertEqual(relink.rsp_object_order(p),
                             ["race__replaycamerastate.obj", "world__entitymgr.obj", "world__firesparks.obj", "nativerefs.obj"])
            self.assertEqual(relink.rsp_object_order(os.path.join(d, "none.rsp")), [])

    def test_order_objs_follows_link_order_then_sorted(self):
        files = ["z.obj", "world__firesparks.obj", "race__replaycamerastate.obj", "b.obj", "world__entitymgr.obj"]
        order = ["world__firesparks.obj", "gone.obj", "race__replaycamerastate.obj", "race__replaycamerastate.obj", "world__entitymgr.obj"]
        self.assertEqual(relink.order_objs(files, order),
                         ["world__firesparks.obj", "race__replaycamerastate.obj", "world__entitymgr.obj", "b.obj", "z.obj"])
        self.assertEqual(relink.order_objs(files, []), sorted(files))

    def test_rebase_line_onto_snapshot(self):
        with tempfile.TemporaryDirectory() as d:
            os.makedirs(os.path.join(d, "obj"))
            for rel in ("obj/race__replaycamerastate.obj", "support.lib"):
                open(os.path.join(d, *rel.split("/")), "w").close()
            self.assertEqual(relink.rebase_line(RSP[0], d), '"%s"' % os.path.join(d, "obj", "race__replaycamerastate.obj"))
            self.assertEqual(relink.rebase_line(RSP[3], d), '"%s"' % os.path.join(d, "support.lib"))
            self.assertEqual(relink.rebase_line(RSP[1], d), RSP[1])        # not in the snapshot: unchanged
            self.assertEqual(relink.rebase_line(RSP[6], d), RSP[6])        # /EXPORT lines are kept


class TestSourceObjects(unittest.TestCase):
    def test_own_replaced_and_absent(self):
        # q23x: finallink.py on a relink folder: most objects lie in the snapshot, the replaced ones in the folder
        lines = ['"D:\\snap\\obj\\game__EventRecords.obj"', '"D:\\r\\obj\\rep_firesparks__world__firesparks.obj"', '"D:\\r\\obj\\rep_world__entitymgr.obj"',
                 '"D:\\r\\obj\\linkpad_0.obj"', '"d3d8ltcg.lib"', "/EXPORT:foo,DATA"]
        src = ["D:\\t\\src\\game\\EventRecords.cpp", "D:\\t\\src\\world\\firesparks.cpp", "D:\\t\\src\\world\\entitymgr.cpp", "D:\\t\\src\\vehicle\\vehicleflags.cpp",
               "D:\\t\\src\\firesparks.cpp"]
        self.assertEqual(relink.source_objects(lines, src, "D:\\t"), {
            src[0]: "D:\\snap\\obj\\game__EventRecords.obj", src[1]: "D:\\r\\obj\\rep_firesparks__world__firesparks.obj", src[2]: "D:\\r\\obj\\rep_world__entitymgr.obj"})

    def test_added(self):
        # q25x: vehicleflags.cpp, added behind b3world.obj, has no object of its own name; an added object never takes the place of a source's own
        a, b, c = "D:\\t\\src\\vehicle\\vehicleflags.cpp", "D:\\t\\src\\world\\b3world.cpp", "D:\\t\\src\\world\\firesparks.cpp"
        lines = ['"D:\\s\\obj\\world__b3world.obj"', '"D:\\r\\obj\\add_vehicleflags__world__b3world.obj"', '"D:\\s\\obj\\world__firesparks.obj"']
        self.assertEqual(relink.source_objects(lines, [a, b, c], "D:\\t"), {a: lines[1].strip('"'), b: lines[0].strip('"'), c: lines[2].strip('"')})
        self.assertEqual(relink.source_objects(lines[:2], [a, b, "D:\\t\\src\\x\\vehicleflags.cpp"], "D:\\t"), {b: lines[0].strip('"')})      # two sources of that name

    def test_replaced_again(self):
        # q27x: a relink on a relink folder replaced a replaced and an added object; finallink.py took 183 functions from the original for that
        a, b, c = "D:\\t\\src\\ai\\aiplanner.cpp", "D:\\t\\src\\vehicle\\vehicleflags.cpp", "D:\\t\\src\\world\\b3world.cpp"
        lines = ['"D:\\r\\obj\\rep_aiplanner__rep_aiplanner__ai__aiplanner.obj"', '"D:\\r\\obj\\rep_vehicleflags__add_vehicleflags__world__b3world.obj"',
                 '"D:\\s\\obj\\world__b3world.obj"']
        self.assertEqual(relink.source_objects(lines, [a, b, c], "D:\\t"), {s: l.strip('"') for s, l in zip((a, b, c), lines)})

    def test_name_that_is_the_end_of_another(self):
        lines = ['"D:\\r\\obj\\rep_buttonsprite__frontend__render__buttonsprite.obj"', '"D:\\s\\obj\\render__buttonsprite.obj"']
        a, b = "D:\\t\\src\\frontend\\render\\buttonsprite.cpp", "D:\\t\\src\\render\\buttonsprite.cpp"
        self.assertEqual(relink.source_objects(lines, [a, b], "D:\\t"), {a: lines[0].strip('"'), b: lines[1].strip('"')})


class TestEbxhuntOrder(unittest.TestCase):
    def test_relink_all_uses_recorded_order(self):
        import ebxhunt
        linked = []
        with tempfile.TemporaryDirectory() as d:
            for b in ("b.obj", "a.obj", "c.obj"):
                open(os.path.join(d, b), "w").close()
            order_file = os.path.join(d, "order.txt")
            with open(order_file, "w") as f:
                f.write("c.obj\nb.obj\n")
            old = (ebxhunt.SNAP, ebxhunt.ORDER_FILE, ebxhunt.link)
            ebxhunt.SNAP, ebxhunt.ORDER_FILE = d, order_file
            ebxhunt.link = lambda name, objs: linked.append(list(objs))
            try:
                ebxhunt.relink_all()
                ebxhunt.relink_all(sort_objs=True)
                os.remove(order_file)
                ebxhunt.relink_all()                  # no record, no --ltcgfull: name-sorted
            finally:
                ebxhunt.SNAP, ebxhunt.ORDER_FILE, ebxhunt.link = old
        self.assertEqual(linked, [["c.obj", "b.obj", "a.obj"], ["a.obj", "b.obj", "c.obj"], ["a.obj", "b.obj", "c.obj"]])


if __name__ == "__main__":
    unittest.main()
