"""python tools/test_finaldata.py: windows() of tools/finaldata.py (q24x)."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import finaldata  # noqa: E402


def spans(wins):
    return [w[:4] for w in finaldata.windows([list(w) + [0] for w in wins])]


# a named object that is too long ends at the next one and does not go on
assert spans([(0, 100, 1000, "g"), (40, 44, 5000, "start-up 1")]) == [[0, 40, 1000, "g"], [40, 44, 5000, "start-up 1"]]
# a run of statics goes on behind the objects inside it, at its own distance, from the next address that code proves
run = [[0, 100, 1000, "run", 0, [0, 48, 72]], [40, 44, 5000, "start-up 1", 0], [60, 64, 6000, "start-up 2", 0]]
assert [w[:4] for w in finaldata.windows(run)] == [
    [0, 40, 1000, "run"], [40, 44, 5000, "start-up 1"], [48, 60, 1048, "run"], [60, 64, 6000, "start-up 2"], [72, 100, 1072, "run"]]
# no proof between two objects: the piece stays unplaced
run = [[0, 100, 1000, "run", 0, [0, 72]], [40, 44, 5000, "start-up 1", 0], [60, 64, 6000, "start-up 2", 0]]
assert [w[:4] for w in finaldata.windows(run)] == [
    [0, 40, 1000, "run"], [40, 44, 5000, "start-up 1"], [60, 64, 6000, "start-up 2"], [72, 100, 1072, "run"]]
# an object that reaches over the run's end leaves nothing behind
run = [[0, 100, 1000, "run", 0, [0, 95]], [90, 120, 5000, "g", 0]]
assert [w[:4] for w in finaldata.windows(run)] == [[0, 90, 1000, "run"], [90, 120, 5000, "g"]]

# (q26x) an address that is the end of the object in front, on both sides, is no vote for the neighbour
import collections  # noqa: E402

import finalpairs  # noqa: E402

C = collections.Counter
glow, shades = (0x5D0, 0x610, 0x408FE0), 0x4094A0           # g_feGlowOffsetsData, 64 bytes, and g_feBoxShadesData behind it in our image
pairs = {0x610: C({0x409020: 8, 0x4094A0: 4})}
assert finalpairs.drop_ends(pairs, [(*glow, shades)]) == [(0x610, 0x409020, 8)] and pairs == {0x610: C({0x4094A0: 4})}
pairs = {0x610: C({0x409020: 8})}
assert finalpairs.drop_ends(pairs, [(*glow, shades)]) == [(0x610, 0x409020, 8)] and pairs == {}
pairs = {0x610: C({0x409020: 8})}                           # the neighbour stands behind it in the game too, or nothing else is known of it
assert finalpairs.drop_ends(pairs, [(*glow, 0x409020)]) == [] and finalpairs.drop_ends(pairs, [(*glow, None)]) == [] and len(pairs) == 1
assert finalpairs.drop_ends({0x610: C({0x409024: 1})}, [(*glow, shades)]) == []        # another address
# .. and an address beside its object goes with that object
kept = [[0x100, 0x140, 0x9000, "front", 0], [0x140, 0x180, 0xA000, "table", 0]]
assert finaldata.edges(kept, {0x140: 0x9040}) == {0x140: 0x9040}           # `p < front + 64`
assert finaldata.edges(kept, {0x138: 0x9FF8}) == {0x138: 0x9FF8}           # `table[i - 2]`
assert finaldata.edges(kept, {0x140: 0xA000, 0x104: 0x9004}) == {}         # their own objects
assert finaldata.edges(kept, {0x140: 0xB000, 0x138: 0xC000, 0x104: None}) == {}         # nobody's: left as a difference one can see
# .. nor do reads in front of the next object: g_2dScratch - 8, named by 7 functions, is where g_appCallback stands in our image
near = [(0x50, 0x499E4C), (0x58, 0x49FAD0)]
pairs = {0x50: C({0x499E4C: 1, 0x49FAC8: 7})}
assert finalpairs.drop_fronts(pairs, near) == [(0x50, 0x49FAC8, 7)] and pairs == {0x50: C({0x499E4C: 1})}
pairs = {0x50: C({0x49FAC8: 7})}                            # nobody confirms the name: it may be wrong, the code decides as before
assert finalpairs.drop_fronts(pairs, near) == [] and len(pairs) == 1
assert finalpairs.drop_fronts({0x50: C({0x499E4C: 1, 0x49FAC8: 7})}, [near[0], (0x150, 0x49FBC8)]) == []        # too far away
# a function pointer is 4 bytes long, whatever the way to the next name is
import mvpsizecheck  # noqa: E402
assert mvpsizecheck.decor_size("?g_appCallback@@3P6AXPBDMMM_N@ZA") == 4
assert mvpsizecheck.decor_size("?g_table@@3PAP6AXXZA") is None and mvpsizecheck.decor_size("?g_verts@@3PAUC2DVertex@@A") is None    # arrays or pointers
pairs = {0x50: C({0x499E4C: 1}), 0x54: C({0x49FACC: 28})}
assert finalpairs.objects(pairs, [(0x50, 0x54, 0x58, "g_appCallback")]) == ({0x50: (0x499E4C - 0x50, 4, 0)}, [(0x54, 0x58, 0x49FACC - 0x54, 28)])
print("test_finaldata: ok")
