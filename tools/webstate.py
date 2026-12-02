"""(wb4) Per-step state diff of two builds (the web build against a native one), to find where they diverge.

usage: python tools/webstate.py SCENE [--a EXE] [--b EXE] [--every 1] [--timeout 400] [--script FILE] [--keep]
       python tools/webstate.py --logs A_err.log B_err.log
  Runs porttest's SCENE (its script, or --script) with both executables, headless, $B3_STATELOG=<every> and
  $B3_STATELOG_V=1 (every race car's and traffic car's position and placement hash per sample: port/render/
  interp.cpp), in parallel, under build/webstate/<scene>_{a,b}/. Default a = build/port/deburn3.exe's
  sibling deburn3_wb4n.exe if present else deburn3.exe (native), b = build/web/deburn3.js (web, under Node).
  Prints: samples compared, the first differing race sample (world time, steps on both sides) with the fields that
  differ (camera / cars / traffic hashes, extra, ui) and the cars / traffic cars whose placement differs, the next
  samples' status (transient differences come back equal), and the front-end samples likewise.
  To look inside the diverging step: dump the game data at those steps (`wait steps>=N` + `dump` script lines,
  build/web/dumpcmp.py) or add probes on both sides (tools/natdbg.py / $B3_WEB_DEBUG_SUBST: pc-port-web.md
  "Race-state parity (wb4)").
"""
import os
import re
import subprocess
import sys
import threading

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import porttest  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STATE_RE = re.compile(r"deburn3: state frame (\d+) steps (\d+) time ([\d.]+) hash (\w+) cars (\d+) traffic (\d+) "
                      r"parts (\w+) (\w+) (\w+) car0 \S+ \S+ \S+ extra (\w+) (\d+) ui (\w+) (\d+)")
FE_RE = re.compile(r"deburn3: festate frame (\d+) steps (\d+) screen (\w+) flow (\w+) cars (\d+) (\w+) ui (\w+) (\d+)")
ITEM_RE = re.compile(r"deburn3:   (car|traffic) (\d+) (\S+) (\S+) (\S+)(?: m (\w+))?")


def parse(path):
    race, fe = [], []
    cur = None
    for line in open(path, encoding="utf-8", errors="replace"):
        m = STATE_RE.search(line)
        if m:
            cur = {"frame": int(m.group(1)), "steps": int(m.group(2)), "time": m.group(3),
                   "f": {"cam": m.group(7), "cars": m.group(8), "traffic": m.group(9), "extra": m.group(10),
                         "nextra": m.group(11), "ui": m.group(13)}, "items": {}}
            race.append(cur)
            continue
        m = ITEM_RE.search(line)
        if m and cur is not None:
            cur["items"][f"{m.group(1)} {m.group(2)}"] = (m.group(3), m.group(4), m.group(5), m.group(6))
            continue
        m = FE_RE.search(line)
        if m:
            cur = None
            fe.append({"frame": int(m.group(1)), "steps": int(m.group(2)),
                       "f": {"screen": m.group(3), "flow": m.group(4), "cars": m.group(6), "ui": m.group(8)}})
    return race, fe


def run(scene_name, exe, rundir, every, timeout, script):
    cfg = porttest.load_config()
    scene = [s for s in cfg["scene"] if s["name"] == scene_name][0]
    import shutil
    if os.path.exists(rundir):
        shutil.rmtree(rundir)
    os.makedirs(rundir)
    src = porttest.hdd_source(scene["hdd"])
    if src:
        shutil.copytree(src, os.path.join(rundir, "hdd"))
    else:
        os.makedirs(os.path.join(rundir, "hdd"))
    lines = open(script, encoding="utf-8").read().splitlines() if script else \
        porttest.expand_script(scene["script"], cfg["macros"])
    with open(os.path.join(rundir, "script.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    env = porttest.port_env(cfg, scene, rundir, "headless", {"B3_STATELOG": str(every), "B3_STATELOG_V": "1"})
    cmd, env = porttest.port_command(exe, env, rundir)
    with open(os.path.join(rundir, "err.log"), "wb") as err:
        try:
            subprocess.run(cmd, cwd=rundir, env=env, stdout=err, stderr=subprocess.STDOUT, timeout=timeout)
        except subprocess.TimeoutExpired:
            pass
    return os.path.join(rundir, "err.log")


def compare(la, lb):
    ra, fa = parse(la)
    rb, fb = parse(lb)
    # front end: keyed by g_frameCount
    ia = {s["steps"]: s for s in fa}
    ib = {s["steps"]: s for s in fb}
    common = sorted(set(ia) & set(ib))
    bad = [k for k in common if ia[k]["f"]["cars"] != ib[k]["f"]["cars"] or ia[k]["f"]["screen"] != ib[k]["f"]["screen"]]
    print(f"front end: {len(common)} samples, {len(bad)} differ (screen / lobby cars)"
          + (f"; first at steps {bad[0]}" if bad else ""))
    # race: in order of world time, per race (the clock goes back at a restart)
    print(f"race: {len(ra)} / {len(rb)} samples")
    n = min(len(ra), len(rb))
    first = None
    for i in range(n):
        a, b = ra[i], rb[i]
        if a["time"] != b["time"]:
            print(f"  sample {i}: times differ ({a['time']} / {b['time']}): the runs fell out of step")
            first = first if first is not None else i
            break
        diff = [k for k in ("cam", "cars", "traffic", "extra", "nextra") if a["f"][k] != b["f"][k]]
        if diff and first is None:
            first = i
        if first is not None and i < first + 12:
            items = sorted(k for k in set(a["items"]) | set(b["items"]) if a["items"].get(k) != b["items"].get(k))
            print(f"  t {a['time']} steps {a['steps']}/{b['steps']}: " + (("differ: " + ", ".join(diff)
                  + (f"; placements: {', '.join(items[:8])}" if items else "")) if diff else "equal"))
    if first is None:
        print("  all common race samples equal (cam, cars, traffic, extra)")
        return 0
    later = sum(1 for i in range(first, n) if any(ra[i]["f"][k] != rb[i]["f"][k] for k in ("cam", "cars", "traffic")))
    print(f"  from the first difference: {later} of {n - first} samples differ in cam / cars / traffic")
    return 1


def main():
    args = sys.argv[1:]
    if args and args[0] == "--logs":
        return compare(args[1], args[2])
    scene = args[0]
    a = os.path.join(ROOT, "build", "port", "deburn3_wb4n.exe")
    if not os.path.exists(a):
        a = os.path.join(ROOT, "build", "port", "deburn3.exe")
    b = os.path.join(ROOT, "build", "web", "deburn3.js")
    every, timeout, script = 1, 400, None
    i = 1
    while i < len(args):
        if args[i] == "--a":
            a = os.path.abspath(args[i + 1]); i += 2
        elif args[i] == "--b":
            b = os.path.abspath(args[i + 1]); i += 2
        elif args[i] == "--every":
            every = int(args[i + 1]); i += 2
        elif args[i] == "--timeout":
            timeout = int(args[i + 1]); i += 2
        elif args[i] == "--script":
            script = os.path.abspath(args[i + 1]); i += 2
        else:
            sys.exit(f"unknown argument {args[i]}")
    base = os.path.join(ROOT, "build", "webstate")
    out = {}
    ts = [threading.Thread(target=lambda k, e: out.__setitem__(k, run(scene, e, os.path.join(base, f"{scene}_{k}"),
                                                                       every, timeout, script)), args=(k, e))
          for k, e in (("a", a), ("b", b))]
    for t in ts:
        t.start()
    for t in ts:
        t.join()
    print(f"a = {os.path.relpath(a, ROOT)}, b = {os.path.relpath(b, ROOT)}")
    return compare(out["a"], out["b"])


if __name__ == "__main__":
    sys.exit(main())
