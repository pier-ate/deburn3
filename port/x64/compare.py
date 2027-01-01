"""Plays test scenes (config/porttest/scenes.toml) with two builds of the port side by side and compares the game's state at every step: the
camera, every race car, the traffic, the front end (tools/webstate.py compares). With --gfx also the pictures that the scenes take.

usage: python port/x64/compare.py [again] [SCENE ..] [--gfx d3d11|vulkan] [--a EXE] [--b EXE] [--every 1] [--t SECONDS]
                                  [--set NAME=VALUE]      default: the scene `race`, without graphics
a is the main checkout's 32-bit build, b the 64-bit one; `again` keeps a's last run. Logs: build/port64/compare/<scene>/{a,b}/err.log
"""
import concurrent.futures
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import porttest  # noqa: E402
import repo_paths  # noqa: E402
import webstate  # noqa: E402
import where  # noqa: E402


def newest32():
    return max(glob.glob(os.path.join(repo_paths.INPUT_ROOT, "build", "port", "deburn3*.exe")), key=os.path.getmtime)


def parse(path, old=webstate.parse):
    """webstate's, with one name for the screens that the port adds (PC SETTINGS ..): they are its own variables, elsewhere in each build"""
    race, fe = old(path)
    for s in fe:
        if int(s["f"]["screen"], 16) >= 0x76C000:
            s["f"]["screen"] = "port"
    return race, fe


webstate.parse = parse


def shots(da, db):
    """compares every picture that the scene's script takes, pixel by pixel; how many differ"""
    names = sorted({os.path.basename(p) for d in (da, db) for p in glob.glob(os.path.join(d, "shot_*.png"))})
    exact, rows = 0, []
    for n in names:
        pa, pb = os.path.join(da, n), os.path.join(db, n)
        if not (os.path.exists(pa) and os.path.exists(pb)):
            rows.append(f"  {n}: only in {'a' if os.path.exists(pa) else 'b'}")
            continue
        m = porttest.img_metrics(porttest.load_img(pa), porttest.load_img(pb), 8)
        exact += m["exact"]
        if not m["exact"]:
            rows.append(f"  {n}: mean difference {m['mad']}, {m['over']:.2%} of the pixels differ visibly, worst tile {m['tile']}")
    print(f"pictures: {len(names)}, {exact} exactly equal")
    print("\n".join(rows[:12]), end="\n" if rows else "")
    return len(rows)


def play(scene, exe, rundir, every, limit, extra, gfx="headless"):
    cfg = porttest.load_config()
    cfg["settings"]["timeout_s"] = limit
    s = dict([s for s in cfg["scene"] if s["name"] == scene][0], timeout_s=limit)
    iso = glob.glob(os.path.join(repo_paths.INPUT_ROOT, "*.iso"))
    env = {"B3_STATELOG": every, "B3_STATELOG_V": "1", "B3_NOMESSAGEBOX": "1", **extra}
    if iso:
        env.update(B3_ISO=iso[0], B3_DVD=None)
    return porttest.run_port(cfg, s, rundir, exe, gfx, env)


def main():
    args, a, b, every, limit, extra = sys.argv[1:], newest32(), os.path.join(ROOT, "build", "port64", "deburn3_x64.exe"), "1", 100, {}
    gfx = "headless"
    while True:
        i = next((i for i, x in enumerate(args) if x.startswith("--")), None)
        if i is None:
            break
        o, v = args[i:i + 2]
        del args[i:i + 2]
        if o == "--a":
            a = os.path.abspath(v)
        elif o == "--b":
            b = os.path.abspath(v)
        elif o == "--every":
            every = v
        elif o == "--gfx":
            gfx = v
        elif o == "--t":
            limit = int(v)
        elif o == "--set":
            extra.update([v.split("=", 1)])
        else:
            sys.exit("unknown option " + o)
    again = "again" in args
    scenes = [x for x in args if x != "again"] or ["race"]
    base = os.path.join(ROOT, "build", "port64", "compare" if gfx == "headless" else "compare_" + gfx)
    print("a =", a, "\nb =", b)
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(8) as ex:
        runs = {(s, k): ex.submit(play, s, e, os.path.join(base, s, k), every, limit, extra, gfx) for s in scenes for k, e in (("a", a), ("b", b))
                if k == "b" or not (again and os.path.exists(os.path.join(base, s, k, "result.json")))}
        for s in scenes:
            if (s, "a") in runs:
                ra = runs[s, "a"].result()
            else:
                with open(os.path.join(base, s, "a", "result.json"), encoding="utf-8") as f:
                    ra = json.load(f)
            rb = runs[s, "b"].result()
            print(f"== {s}: a {ra['status']} in {ra['seconds']} s, b {rb['status']} in {rb['seconds']} s")
            bad |= webstate.compare(*(os.path.join(base, s, k, "err.log") for k in "ab")) or rb["status"] != "PASS"
            if gfx != "headless":
                bad |= shots(os.path.join(base, s, "a"), os.path.join(base, s, "b")) > 0
            if rb["status"] != "PASS":
                text = open(os.path.join(base, s, "b", "err.log"), encoding="latin-1").read()
                lines = [x.rstrip()[:300] for x in text.splitlines() if not re.search(r"state frame|^deburn3:   ", x)]
                print("\n".join("    " + x for x in lines[-10:]))
                print(where.report(text))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
