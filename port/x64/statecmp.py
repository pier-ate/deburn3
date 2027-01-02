"""Compares the game state that two runs logged at every step ($B3_STATELOG=1, $B3_STATELOG_V=1: port/render/interp.cpp).

usage: python port/x64/statecmp.py A/err.log B/err.log        (port/x64/compare.py plays the scenes and calls compare())
"""
import re
import sys

STATE_RE = re.compile(r"deburn3: state frame (\d+) steps (\d+) time ([\d.]+) hash (\w+) cars (\d+) traffic (\d+) "
                      r"parts (\w+) (\w+) (\w+) car0 \S+ \S+ \S+ extra (\w+) (\d+) ui (\w+) (\d+)")
FE_RE = re.compile(r"deburn3: festate frame (\d+) steps (\d+) screen (\w+) flow (\w+) cars (\d+) (\w+) ui (\w+) (\d+)")
ITEM_RE = re.compile(r"deburn3:   (car|traffic) (\d+) (\S+) (\S+) (\S+)(?: m (\w+))?")
RACE = ("cam", "cars", "traffic", "extra", "nextra")


def parse(path):
    """(samples of the races, samples of the front end)"""
    race, fe, cur = [], [], None
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = STATE_RE.search(line)
            if m:
                cur = {"steps": int(m.group(2)), "time": m.group(3), "f": dict(zip(RACE, m.group(7, 8, 9, 10, 11))), "items": {}}
                race.append(cur)
                continue
            m = ITEM_RE.search(line)
            if m and cur is not None:
                cur["items"][f"{m.group(1)} {m.group(2)}"] = m.group(3, 4, 5, 6)
                continue
            m = FE_RE.search(line)
            if m:
                cur = None
                # the screens that the port adds (PC SETTINGS ..) are its own variables, elsewhere in each build
                screen = "port" if int(m.group(3), 16) >= 0x76C000 else m.group(3)
                fe.append({"steps": int(m.group(2)), "screen": screen, "cars": m.group(6)})
    return race, fe


def compare(la, lb):
    """prints what differs; 1 when a race does or when there is nothing to compare"""
    (ra, fa), (rb, fb) = parse(la), parse(lb)
    ia, ib = ({s["steps"]: s for s in f} for f in (fa, fb))
    common = sorted(set(ia) & set(ib))
    bad = [k for k in common if ia[k] != ib[k]]
    print(f"front end: {len(common)} samples, {len(bad)} differ (screen / lobby cars)" + (f"; first at steps {bad[0]}" if bad else ""))
    print(f"race: {len(ra)} / {len(rb)} samples")
    first = None
    n = min(len(ra), len(rb))
    for i in range(n):
        a, b = ra[i], rb[i]
        if a["time"] != b["time"]:
            print(f"  sample {i}: times differ ({a['time']} / {b['time']}): the runs fell out of step")
            first = i if first is None else first
            break
        diff = [k for k in RACE if a["f"][k] != b["f"][k]]
        if diff and first is None:
            first = i
        if first is not None and i < first + 12:
            items = sorted(k for k in set(a["items"]) | set(b["items"]) if a["items"].get(k) != b["items"].get(k))
            print(f"  t {a['time']} steps {a['steps']}/{b['steps']}: " +
                  ("differ: " + ", ".join(diff) + (f"; placements: {', '.join(items[:8])}" if items else "") if diff else "equal"))
    if not common and not n:
        print("  nothing to compare")
        return 1
    if first is None:
        print("  all common race samples equal (cam, cars, traffic, extra)")
        return 0
    later = sum(any(ra[i]["f"][k] != rb[i]["f"][k] for k in RACE[:3]) for i in range(first, n))
    print(f"  from the first difference: {later} of {n - first} samples differ in cam / cars / traffic")
    return 1


if __name__ == "__main__":
    sys.exit(compare(*sys.argv[1:3]))
