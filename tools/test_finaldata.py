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
print("test_finaldata: ok")
