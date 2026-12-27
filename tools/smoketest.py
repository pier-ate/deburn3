#!/usr/bin/env python3
"""Agentless smoke test for the Burnout 3 MVP build: run it in xemu, decide PASS/FAIL by itself, write a report.

usage:
  python tools/smoketest.py --profile boot|race|loop [--link build/mvp_82c] [--xiso C:/Tools/b3_mvp_22.xiso]
                            [--port 1246] [--timeout S] [--original] [--hdd FILE]
  python tools/smoketest.py --profile race --analyze build/xemurun/runs/<ts>_<name>   # re-judge a finished run
  python tools/smoketest.py --record-golden build/smoke/<ts>_<profile>               # store goldens from a good run
  python tools/smoketest.py --profile boot --dry-run                                 # print the xemurun command

Exit code: 0 PASS, 1 FAIL, 2 infrastructure error (no xemu, no run log, unresolvable symbol, ...).
Report: build/smoke/<ts>_<profile>/report.json (+ summary.txt, the checkpoint shots, a copy of xemurun's stdout).
Docs: docs/research/emulator.md, section "Smoke test".

How it decides (all from xemurun's run.log, no model involved):
  * MILESTONES: the macro's own log lines ("macro step 3/12", "MACRO DONE") and --break hits of game functions
    (BREAK <fn> #N, logged with --break-log so the run continues). Each has an expected time and a generous window.
  * FAILURE: any FAULT / KeBugCheck / STOP / MACRO STALLED / "stopped at trap" line, xemurun exiting non-zero or
    ending (timeout) before the last milestone, a milestone outside its window, more silenced traps / distinct trap
    names than allowed, or a trap name that the golden run did not have.
  * SCREENSHOTS (WARN only): one timer shot per checkpoint (milestone + delay) is downscaled and compared with the
    golden (tools/smoke_golden/<profile>/<checkpoint>.png) by mean absolute difference and histogram distance, plus
    sanity (not black, not one flat colour).
Every wait here has a timeout: the run is killed when the last milestone and its checkpoint shots are in, when a
fault was seen, or at the hard deadline (xemurun --timeout + 90 s). Only the xemurun/xemu this tool started is killed.
"""
import argparse
import datetime
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time

from PIL import Image, ImageChops, ImageStat

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
RUNS = os.path.join(ROOT, "build", "xemurun", "runs")
SMOKE = os.path.join(ROOT, "build", "smoke")
GOLDEN = os.path.join(HERE, "smoke_golden")
KEYS_FILE = os.path.join(HERE, "macros", "race_start.keys")
ORIG_XISO = "C:/Tools/b3.xiso"
DEFAULT_XISO = "C:/Tools/b3_mvp_22.xiso"
DEFAULT_HDD = "C:/Tools/xemu/hdd_macro_base.qcow2"
POKE_LAP_OURS = "?g_raceState@@3UCRaceState@@A+0x13e0=1"     # the player's numLaps (docs/research/mvp-link.md)
POKE_LAP_ORIG = "0x73B564=1"
TITLEBAR_ROWS = 60                  # xemu window title + menu bar in a PrintWindow shot
GOLDEN_SIZE = (64, 48)
BREAK_LOG = 8                       # xemurun logs the first N hits of each --break

# ---------------------------------------------------------------------------------------------------------------
# Profiles. A milestone is either a macro log line (kind "log": regex on the xemurun log body) or the Nth hit of a
# game function (kind "break": `sym` = prefix of the decorated name in our link's map, `va` = original address).
# expect = seconds on the run clock (the [ t s] column of run.log) in a good run of our build; the window is
# [expect*0.7-10, expect*1.4+40] (widened by --tolerance).
# ---------------------------------------------------------------------------------------------------------------


def L(name, regex, expect, desc):
    return dict(name=name, kind="log", regex=regex, expect=expect, desc=desc)


def B(name, sym, va, hit, expect, desc):
    return dict(name=name, kind="break", sym=sym, va=va, hit=hit, expect=expect, desc=desc)


# Expected times are from build/smoke runs of mvp_82c on 2026-10-10 (boot varies +-20 s between runs; everything after
# the race start is keyed to the race clock, so the loop's later steps move with the boot only).
# EntityMgr_StartRace hit #1 is the boot-time init (7.5 s), #2 the race 1 load, #3 the post-race flow (autosave),
# #4 the race 2 load. OnRaceFinished (SetupFrontEnd alias in the map) runs once per finished race (the player's results
# request); CRacer::Retire also fires for each rival, so it is not used.
# race_start.keys has 12 steps (race = step 12/12); race.keys has 13 (cursor step counted: race = step 13/13).
M_TITLE = L("title", r"macro step 3/\d+", 19, "title screen built (Prepare, macro step 3)")
M_PROFILE = L("profile_loaded", r"macro step 7/\d+", 32, "profile loaded: DRIVER DETAILS / Load successful (macro step 7)")
M_MENU = L("main_menu", r"macro step 8/\d+", 37, "main menu up, cursor on SINGLE EVENT (macro step 8)")
M_RACE1 = L("race1_start", r"macro step (?:12/12|13/\d+)", 45, "race 1 start (0x1674B0 / race screen, last macro step)")
M_START1 = B("race1_load", "?EntityMgr_StartRace@@", 0x1AACB0, 2, 38, "EntityMgr_StartRace #2: race 1 loaded")
M_FIN1 = B("race1_finish", "?OnRaceFinished@@", 0x61FC0, 1, 206, "OnRaceFinished #1: race 1 finished, results request built")
M_SAVE = B("autosave", "?Activate@CB3AutoSavePage@@", 0x6FCF0, 1, 212, "AUTOSAVE screen activated")
M_PTS = B("burnout_points", "?PrepareEventPointsPage@@", 0x76430, 1, 216, "PrepareEventPointsPage mode 0: BURNOUT POINTS")
M_BRK = B("takedown_breakdown", "?PrepareEventPointsPage@@", 0x76430, 2, 226, "PrepareEventPointsPage mode 1: TAKEDOWN BREAKDOWN")
M_START2 = B("race2_load", "?EntityMgr_StartRace@@", 0x1AACB0, 4, 243, "EntityMgr_StartRace #4: race 2 loaded")
M_FIN2 = B("race2_finish", "?OnRaceFinished@@", 0x61FC0, 2, 405, "OnRaceFinished #2: race 2 finished")
# loop.keys (user recording, 1-lap pokes) on the original, 2026-10-10: autosave 207, points 211, breakdown 221,
# race 2 load 238, race 2 finish 400 (the expects below are those, +5 s for our build).

PROFILES = {
    "boot": dict(
        desc="boot -> intro skip -> title -> profile -> main menu",
        timeout=150, then_keys="", pokes=[], shots="10:3",
        milestones=[M_TITLE, M_PROFILE, M_MENU],
        checkpoints=[("title", "title", 3.0, 0.25), ("main_menu", "main_menu", None, 0.20)],
    ),
    "race": dict(
        desc="boot -> race 1 (1 lap, user macro race.keys: RT held + 2 boosts) -> the player finishes",
        timeout=330, keys_file="race.keys", then_keys="", pokes=["step13+3"], shots="race+0:5",
        milestones=[M_TITLE, M_MENU, M_RACE1, M_START1, M_FIN1],
        checkpoints=[("race_start", "race1_start", None, 0.30), ("race_hud", "race1_start", 30.0, 0.35),
                     ("race_boost", "race1_start", 94.0, 0.35),     # inside the macro's first boost (A held +91.6..+96 s)
                     ("race_finish", "race1_finish", 30.0, 0.25)],
    ),
    "loop": dict(
        desc="two-race loop (user macro loop.keys, 1 lap each): race 1 -> results -> autosave -> points -> breakdown -> select -> race 2 -> finish",
        timeout=700, keys_file="loop.keys", then_keys="", pokes=["step13+3", "step23+3"], shots="20:5",     # absolute: "race+" counts from the macro's last anchor (race 2), so race 1 got no shots (r83)
        milestones=[M_TITLE, M_MENU, M_RACE1, M_START1, M_FIN1, M_SAVE, M_PTS, M_BRK, M_START2, M_FIN2],
        checkpoints=[("race_hud", "race1_start", 30.0, 0.35), ("race_boost", "race1_start", 94.0, 0.35),
                     ("race_finish", "race1_finish", 30.0, 0.25),
                     ("results", "race1_finish", 45.0, 0.30), ("autosave", "autosave", 6.0, 0.30),
                     ("points", "burnout_points", 5.0, 0.30), ("breakdown", "takedown_breakdown", 3.5, 0.30),
                     ("race2_hud", "race2_load", 60.0, 0.35), ("race2_finish", "race2_finish", 26.0, 0.25)],
    ),
}

# ---------------------------------------------------------------------------------------------------------------
# Log patterns (formats: tools/xemurun.py report()).
# ---------------------------------------------------------------------------------------------------------------
RE_LINE = re.compile(r"^\[\s*([\d.]+)s\]\s?(.*)$")
RE_BREAK = re.compile(r"^BREAK (\S+) #(\d+) ")
RE_SHOT = re.compile(r"^shot(?: race\+[\d.]+s)?(?:\s+shot=(\S+))?\s*$")
RE_TRAP = re.compile(r"(?:^|\s)TRAP id=\d+ (\S+) va=")
RE_SILENCED = re.compile(r"^SILENCED trap (\S+) ")
RE_PID = re.compile(r"^xemu pid (\d+) started")
RE_END = re.compile(r"^end: (.*)")
FATAL = [  # (regex, label)
    (re.compile(r"^FAULT (\S+)"), "FAULT"),
    (re.compile(r"^(KeBugCheck\w*|HalReturnToFirmware)\b.*\bcode="), "KERNEL"),
    (re.compile(r"^STOP "), "STOP"),
    (re.compile(r"^MACRO STALLED"), "MACRO STALLED"),
    (re.compile(r"^stopped at trap"), "TRAP STOP"),
]


class Analyzer:
    """Feeds on run.log lines (live or offline) and collects everything the verdict needs."""

    def __init__(self, milestones, specs):
        self.ms = milestones
        self.specs = specs                      # milestone name -> BREAK spec string as passed to xemurun
        self.times = {}                         # milestone name -> run-clock seconds
        self.hits = {}                          # (spec, n) -> t
        self.mshot = {}                         # log milestone name -> png on its own log line (or None)
        self.faults = []                        # (t, label, text)
        self.trap_t = {}                        # trap name -> run-clock second of its first hit / silencing
        self.silenced = []                      # (name, t)
        self.null_calls = 0
        self.shots = []                         # (t, rel png path or None)
        self.pid = None
        self.end = None
        self.last_t = 0.0
        self.fatal_t = None
        self.lines = 0
        self._log_ms = [(m, re.compile(m["regex"])) for m in milestones if m["kind"] == "log"]

    def feed(self, line):
        line = line.rstrip("\r\n")
        self.lines += 1
        m = RE_LINE.match(line)
        if not m:
            return
        t, body = float(m.group(1)), m.group(2)
        self.last_t = max(self.last_t, t)
        mt = RE_TRAP.search(body)
        if mt:
            self.trap_t.setdefault(mt.group(1), t)
        ms = RE_SILENCED.match(body)
        if ms:
            self.trap_t.setdefault(ms.group(1), t)
            self.silenced.append((ms.group(1), t))
            return
        mb = RE_BREAK.match(body)
        if mb:
            self.hits.setdefault((mb.group(1), int(mb.group(2))), t)
            for ms_ in self.ms:
                if ms_["kind"] == "break" and ms_["name"] not in self.times:
                    if (self.specs.get(ms_["name"]) or "").lower() == mb.group(1).lower() \
                            and int(mb.group(2)) == ms_["hit"]:
                        self.times[ms_["name"]] = t
            return
        for ms_, rx in self._log_ms:
            if ms_["name"] not in self.times and rx.search(body):
                self.times[ms_["name"]] = t
                msn = re.search(r"\s+shot=(\S+)\s*$", body)       # the macro's own shot at that instant
                self.mshot[ms_["name"]] = msn.group(1) if msn else None
        msh = RE_SHOT.match(body)
        if msh:
            self.shots.append((t, msh.group(1)))
            return
        for rx, label in FATAL:
            if rx.match(body):
                self.faults.append((t, label, body[:240]))
                if self.fatal_t is None:
                    self.fatal_t = t
                break
        if body.startswith("NULL CALL"):
            self.null_calls += 1
        mp = RE_PID.match(body)
        if mp:
            self.pid = int(mp.group(1))
        me = RE_END.match(body)
        if me:
            self.end = me.group(1)


# ---------------------------------------------------------------------------------------------------------------
def parse_map(path):
    names = []
    rx = re.compile(r"^\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+[0-9a-f]{8}\s")
    with open(path, encoding="latin1") as f:
        for line in f:
            m = rx.match(line)
            if m:
                names.append(m.group(1))
    return names


def resolve_symbol(names, prefix):
    cand = [n for n in names if n.startswith(prefix)]
    if len(cand) == 1:
        return cand[0]
    if len(cand) > 1:
        raise SystemExit(f"INFRA: map symbol prefix {prefix!r} is ambiguous: {cand[:6]}")
    raise SystemExit(f"INFRA: map symbol prefix {prefix!r} not found in the map")


def latest_link():
    best, bt = None, 0
    base = os.path.join(ROOT, "build")
    for d in os.listdir(base):
        x = os.path.join(base, d, "default.xbe")
        if d.startswith("mvp") and os.path.isfile(x) and os.path.isfile(os.path.join(base, d, "default.map")):
            if os.path.getmtime(x) > bt:
                best, bt = os.path.join(base, d), os.path.getmtime(x)
    return best


def sha1(path):
    h = hashlib.sha1()
    with open(path, "rb") as f:
        for blk in iter(lambda: f.read(1 << 20), b""):
            h.update(blk)
    return h.hexdigest()


def keys_file_for(prof):
    return os.path.join(HERE, "macros", prof["keys_file"]) if prof.get("keys_file") else KEYS_FILE


def build_command(a, prof, milestones, link, specs):
    py, xr = sys.executable, os.path.join(HERE, "xemurun.py")
    timeout = a.timeout or prof["timeout"]
    cmd = [py, xr]
    if a.original:
        cmd += [ORIG_XISO, "--timeout", str(timeout), "--skip-traps", "--port", str(a.port)]
    else:
        cmd += [os.path.join(link, "default.xbe"), "--map", os.path.join(link, "default.map"),
                "--traps", os.path.join(link, "traps.csv"), "--exe", os.path.join(link, "default.exe"),
                "--timeout", str(timeout), "--skip-traps", "--max-skips", "1000000", "--silence-traps", "20",
                "--xiso", a.xiso, "--port", str(a.port)]
    cmd += ["--hdd", a.hdd, "--keys-file", keys_file_for(prof), "--macro-timeout", "90", "--no-key-shots"]
    if prof["then_keys"]:
        cmd += ["--macro-then-keys", prof["then_keys"]]
    lap = POKE_LAP_ORIG if a.original else POKE_LAP_OURS
    for t in prof["pokes"]:
        cmd += ["--poke", f"{t}:{lap}"]
    cmd += ["--shots", prof["shots"]]
    seen = set()
    for m in milestones:
        if m["kind"] == "break" and specs[m["name"]] not in seen:
            seen.add(specs[m["name"]])
            cmd += ["--break", specs[m["name"]]]
    if seen:
        cmd += ["--break-log", str(BREAK_LOG)]
    return cmd, timeout


# ---------------------------------------------------------------------------------------------------------------
def pid_alive(pid):
    try:
        out = subprocess.run(["tasklist", "/FI", f"PID eq {pid}", "/NH"], capture_output=True, text=True,
                             timeout=20).stdout
    except (OSError, subprocess.TimeoutExpired):
        return False
    return re.search(rf"\b{pid}\b", out) is not None


def kill_tree(pid):
    try:
        subprocess.run(["taskkill", "/PID", str(pid), "/T", "/F"], capture_output=True, timeout=30)
    except (OSError, subprocess.TimeoutExpired):
        pass


def find_run_dir(stem, before, t_start):
    if not os.path.isdir(RUNS):
        return None
    for d in sorted(os.listdir(RUNS), reverse=True):
        if d in before or not d.endswith("_" + stem):
            continue
        if os.path.getmtime(os.path.join(RUNS, d)) >= t_start - 5:
            return os.path.join(RUNS, d)
    return None


def need_time(an, prof, ms_by_name):
    """Run-clock second by which the last milestone and the last checkpoint shot are in the log."""
    need = 0.0
    for m in prof["milestones"]:
        t = an.times.get(m["name"])
        if t is None:
            return None
        need = max(need, t)
    interval = float(prof["shots"].split(":")[1])
    for name, mname, delay, _ in prof["checkpoints"]:
        need = max(need, an.times[mname] + (delay or 0.0) + interval + 1.5)
    return need


def run_emulator(cmd, timeout, outdir, an, prof, stem, ms_by_name, verbose):
    """Start xemurun and follow its run.log. Returns (rc, run_dir, killed_by_us, infra_error)."""
    before = set(os.listdir(RUNS)) if os.path.isdir(RUNS) else set()
    t_start = time.time()
    out = open(os.path.join(outdir, "xemurun.out"), "w", encoding="utf-8", errors="replace")
    p = subprocess.Popen(cmd, cwd=ROOT, stdout=out, stderr=subprocess.STDOUT)
    deadline = t_start + timeout + 90
    run_dir, fh, buf, killed, infra = None, None, b"", None, None
    last_print = 0.0
    try:
        while True:
            rc = p.poll()
            if run_dir is None:
                run_dir = find_run_dir(stem, before, t_start)
            if run_dir and fh is None and os.path.isfile(os.path.join(run_dir, "run.log")):
                fh = open(os.path.join(run_dir, "run.log"), "rb")
            if fh:
                buf += fh.read()
                *full, buf = buf.split(b"\n")
                for ln in full:
                    an.feed(ln.decode("utf-8", "replace"))
            if verbose and time.time() - last_print > 30:
                last_print = time.time()
                print(f"  [{time.time() - t_start:5.0f}s wall] run clock {an.last_t:6.1f}s, milestones "
                      f"{len(an.times)}/{len(prof['milestones'])}, faults {len(an.faults)}", flush=True)
            if rc is not None:
                break
            nd = need_time(an, prof, ms_by_name)
            if nd is not None and an.last_t >= nd:
                killed = "all milestones and checkpoint shots collected"
            elif an.fatal_t is not None and an.last_t >= an.fatal_t + 4:
                killed = "fault seen"
            elif time.time() > deadline:
                killed = "hard deadline (timeout + 90 s)"
            elif p.poll() is None and run_dir is None and time.time() - t_start > 120:
                killed, infra = "no run directory after 120 s", "xemurun produced no run.log"
            if killed:
                kill_tree(p.pid)
                break
            time.sleep(1.5)
        try:
            p.wait(timeout=30)
        except subprocess.TimeoutExpired:
            kill_tree(p.pid)
        if fh:                                   # drain what xemurun wrote last
            buf += fh.read()
            for ln in buf.split(b"\n"):
                if ln:
                    an.feed(ln.decode("utf-8", "replace"))
        rc = p.returncode
    finally:
        if p.poll() is None:
            kill_tree(p.pid)
        if fh:
            fh.close()
        out.close()
        if an.pid and pid_alive(an.pid):          # the xemu this run started; xemurun did not get to close it
            kill_tree(an.pid)
    return rc, run_dir, killed, infra


# ---------------------------------------------------------------------------------------------------------------
def thumb(path, size):
    im = Image.open(path).convert("RGB")
    w, h = im.size
    im = im.crop((0, min(TITLEBAR_ROWS, h // 4), w, h))
    return im.resize(size, Image.BOX)


def hist_dist(a, b):
    ha, hb = a.convert("L").histogram(), b.convert("L").histogram()
    # 32 bins, normalised L1/2: 0 = same brightness distribution, 1 = disjoint
    def bins(h):
        return [sum(h[i * 8:(i + 1) * 8]) for i in range(32)]
    ba, bb = bins(ha), bins(hb)
    na, nb = float(sum(ba)) or 1.0, float(sum(bb)) or 1.0
    return sum(abs(x / na - y / nb) for x, y in zip(ba, bb)) / 2


def shot_check(png, golden_png, thr):
    """-> dict(mad, hist, mean, std, status, notes)"""
    res = dict(png=png, golden=golden_png, mad=None, hist=None, mean=None, std=None, status="OK", notes=[])
    try:
        im = thumb(png, GOLDEN_SIZE)
    except OSError as e:
        res.update(status="WARN", notes=[f"cannot read shot: {e}"])
        return res
    st = ImageStat.Stat(im.convert("L"))
    res["mean"], res["std"] = round(st.mean[0], 1), round(st.stddev[0], 1)
    if res["mean"] < 4:
        res["notes"].append("all black")
    elif res["std"] < 3:
        res["notes"].append("one flat colour")
    if golden_png and os.path.isfile(golden_png):
        g = Image.open(golden_png).convert("RGB")
        im2 = thumb(png, g.size)
        d = ImageStat.Stat(ImageChops.difference(im2, g)).mean
        res["mad"] = round(sum(d) / len(d) / 255.0, 4)
        res["hist"] = round(hist_dist(im2, g), 4)
        if res["mad"] > thr:
            res["notes"].append(f"differs from golden (mad {res['mad']:.3f} > {thr:.2f})")
        elif res["hist"] > 0.5:
            res["notes"].append(f"brightness histogram differs (hist {res['hist']:.2f})")
    else:
        res["notes"].append("no golden")
    if res["notes"] and res["notes"] != ["no golden"]:
        res["status"] = "WARN"
    return res


def pick_shot(an, target_t, interval):
    """The timer shot closest to run-clock target_t (within one interval + 3 s); None if there is none."""
    best = None
    for t, p in an.shots:
        if best is None or abs(t - target_t) < abs(best[0] - target_t):
            best = (t, p)
    if best is None or abs(best[0] - target_t) > interval + 3:
        return None
    return best


def evaluate(a, prof, an, rc, killed, infra, run_dir, golden_dir):
    """Build the report dict and the list of FAIL reasons / WARNs from an Analyzer."""
    fails, warns = [], []
    tol = a.tolerance
    ms_rows = []
    for m in prof["milestones"]:
        t = an.times.get(m["name"])
        e = m.get("expect")
        row = dict(name=m["name"], desc=m["desc"], expect=e, actual=t, status="OK")
        if t is None:
            row["status"] = "MISS"
            fails.append(f"milestone {m['name']} never reached ({m['desc']})")
        elif e is not None and not a.original:
            lo, hi = (e * 0.7 - 10) / tol, (e * 1.4 + 40) * tol
            row["window"] = [round(lo, 1), round(hi, 1)]
            if t > hi:
                row["status"] = "LATE"
                fails.append(f"milestone {m['name']} at {t:.1f}s is later than {hi:.0f}s (expected ~{e}s)")
            elif t < lo:
                row["status"] = "EARLY"
                fails.append(f"milestone {m['name']} at {t:.1f}s is earlier than {lo:.0f}s (expected ~{e}s)")
        ms_rows.append(row)
    if an.faults:
        for t, label, text in an.faults[:6]:
            fails.append(f"{label} at {t:.1f}s: {text}")
    if an.null_calls:
        warns.append(f"{an.null_calls} null-call skip(s) logged")
    if rc not in (0, None) and not killed:
        fails.append(f"xemurun exit code {rc}" + (" (macro stalled)" if rc == 3 else
                                                  " (xemu closed the GDB connection)" if rc == 4 else ""))
    if an.end and "timeout" in an.end and any(r["status"] == "MISS" for r in ms_rows):
        fails.append("xemurun reached its timeout before the last milestone")

    gold = {}
    gj = os.path.join(golden_dir, "golden.json")
    if os.path.isfile(gj) and not a.original:
        try:
            gold = json.load(open(gj))
        except (OSError, ValueError):
            warns.append("golden.json unreadable")
    # Only traps up to the last milestone reached (+3 s) count: what runs after it depends on when the run was
    # stopped (golden and new run both cut there), not on the build.
    cutoff = (max(an.times.values()) + 3.0) if an.times else an.last_t
    traps = sorted(n for n, t in an.trap_t.items() if t <= cutoff)
    n_silenced = sum(1 for _, t in an.silenced if t <= cutoff)
    gtraps = set(gold.get("traps", []))
    new = sorted(set(traps) - gtraps) if gold else []
    gold_n = len(gtraps) if gold else None
    max_traps = a.max_traps if a.max_traps is not None else ((gold_n + 10) if gold else 80)
    max_sil = a.max_silenced if a.max_silenced is not None else ((gold.get("silenced", 0) + 8) if gold else 40)
    if new and not a.original:
        fails.append(f"{len(new)} NEW trap(s) vs the golden run: " + ", ".join(new[:6]) + (" ..." if len(new) > 6 else ""))
    if len(traps) > max_traps and not a.original:
        fails.append(f"{len(traps)} distinct traps hit (limit {max_traps})")
    if n_silenced > max_sil and not a.original:
        fails.append(f"{n_silenced} silenced traps (limit {max_sil})")
    if not gold and not a.original:
        warns.append("no golden traps/shots for this profile (run --record-golden)")

    shots = []
    interval = float(prof["shots"].split(":")[1])
    for name, mname, delay, thr in prof["checkpoints"]:
        t0 = an.times.get(mname)
        row = dict(name=name, milestone=mname, delay=delay, status="SKIP", notes=[])
        if t0 is None:
            row["notes"] = ["milestone not reached"]
            shots.append(row)
            continue
        if delay is None and an.mshot.get(mname):         # the shot xemurun took on the milestone's own line
            ps = (t0, an.mshot[mname])
        else:
            ps = pick_shot(an, t0 + (delay or 0.0), interval)
        if ps is None:
            row.update(status="WARN", notes=["no shot taken near the checkpoint"])
        elif ps[1] is None:
            row.update(status="WARN", notes=["shot was black (not kept)"], t=ps[0])
        else:
            png = os.path.join(ROOT, ps[1])
            gp = os.path.join(golden_dir, name + ".png")
            row.update(shot_check(png, None if a.original else gp, thr))
            row["t"] = ps[0]
            row["png"] = ps[1]
        if row["status"] == "WARN":
            warns.append(f"shot {name}: " + "; ".join(row["notes"]))
        shots.append(row)

    verdict = "FAIL" if fails else "PASS"
    rep = dict(verdict=verdict, fails=fails, warns=warns, milestones=ms_rows, shots=shots,
               traps=dict(distinct=len(traps), silenced=n_silenced, new=new, cutoff_s=round(cutoff, 1), limit_distinct=max_traps,
                          limit_silenced=max_sil, names=traps),
               faults=[dict(t=t, kind=k, text=x) for t, k, x in an.faults],
               xemurun=dict(rc=rc, ended=an.end, stopped_by_smoketest=killed, infra=infra, run_dir=
                            os.path.relpath(run_dir, ROOT) if run_dir else None, run_clock=an.last_t))
    return rep


def record_golden(a, rep, an_traps, an_sil, prof_name, src):
    gd = os.path.join(GOLDEN, prof_name)
    os.makedirs(gd, exist_ok=True)
    n = 0
    traps, sil, times = set(an_traps), an_sil, {m["name"]: m["actual"] for m in rep["milestones"]}
    gj = os.path.join(gd, "golden.json")
    if a.merge_traps and os.path.isfile(gj):      # keep the shots and times, widen the trap set
        old = json.load(open(gj))
        traps |= set(old.get("traps", []))
        sil = max(sil, old.get("silenced", 0))
        times = old.get("milestone_times", times)
    else:
        for s in rep["shots"]:
            if s.get("png"):
                im = thumb(os.path.join(ROOT, s["png"]), GOLDEN_SIZE)
                im.save(os.path.join(gd, s["name"] + ".png"), optimize=True)
                n += 1
    json.dump(dict(profile=prof_name, source=src, recorded=datetime.datetime.now().isoformat(timespec="seconds"),
                   traps=sorted(traps), silenced=sil, milestone_times=times), open(gj, "w"), indent=1)
    return gd, n


def table(rep, prof_name, mode):
    out = [f"SMOKE TEST {prof_name} ({mode})  ->  {rep['verdict']}", ""]
    out.append(f"{'milestone':<20}{'expect':>8}{'actual':>9}  {'window':<13}status")
    for r in rep["milestones"]:
        w = r.get("window")
        out.append(f"{r['name']:<20}{(str(r['expect']) if r['expect'] is not None else '-'):>8}"
                   f"{(format(r['actual'], '.1f') if r['actual'] is not None else '-'):>9}  "
                   f"{(f'{w[0]:.0f}-{w[1]:.0f}' if w else '-'):<13}{r['status']}")
    out.append("")
    t = rep["traps"]
    out.append(f"faults: {len(rep['faults'])}   traps: {t['distinct']} distinct (limit {t['limit_distinct']}), "
               f"{t['silenced']} silenced (limit {t['limit_silenced']}), new vs golden: {len(t['new'])}")
    out.append("")
    out.append(f"{'screenshot':<14}{'at':>7}  {'mad':>6} {'hist':>6} {'mean':>6} {'std':>6}  status")
    for s in rep["shots"]:
        f = lambda v, p=3: "-" if v is None else format(v, f".{p}f")  # noqa: E731
        out.append(f"{s['name']:<14}{f(s.get('t'), 1):>7}  {f(s.get('mad')):>6} {f(s.get('hist')):>6} "
                   f"{f(s.get('mean'), 1):>6} {f(s.get('std'), 1):>6}  {s['status']}"
                   + ("  " + "; ".join(s["notes"]) if s["notes"] else ""))
    for w in rep["warns"]:
        out.append("WARN  " + w)
    for x in rep["fails"]:
        out.append("FAIL  " + x)
    x = rep["xemurun"]
    out.append(f"xemurun rc={x['rc']} ended={x['ended']!r} stopped_by_smoketest={x['stopped_by_smoketest']!r} "
               f"run={x['run_dir']}")
    return "\n".join(out)


def parse_extra(spec):
    """--add-milestone NAME=SYMPREFIX|0xVA[:HIT]  (ad-hoc break milestone; no expected time)"""
    name, _, rest = spec.partition("=")
    if not name or not rest:
        raise SystemExit("INFRA: --add-milestone wants NAME=SYMPREFIX|0xVA[:HIT]")
    hit = 1
    m = re.match(r"^(.*):(\d+)$", rest)
    if m:
        rest, hit = m.group(1), int(m.group(2))
    va = int(rest, 16) if rest.lower().startswith("0x") else 0
    return B(name, rest, va, hit, None, f"ad-hoc: {rest} hit #{hit}")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], formatter_class=argparse.RawTextHelpFormatter)
    ap.add_argument("--profile", choices=sorted(PROFILES), help="boot | race | loop")
    ap.add_argument("--link", help="link dir with default.xbe/.map/traps.csv/default.exe (default: the newest build/mvp*)")
    ap.add_argument("--build", action="store_true", help="run `python tools/mvplink.py --out <link>` first (slow)")
    ap.add_argument("--xiso", default=DEFAULT_XISO)
    ap.add_argument("--port", type=int, default=1246)
    ap.add_argument("--hdd", default=DEFAULT_HDD)
    ap.add_argument("--timeout", type=float, default=0, help="xemurun --timeout in seconds (default: the profile's)")
    ap.add_argument("--original", action="store_true", help="run the profile on the original (C:/Tools/b3.xiso) "
                    "as a reference: milestones by VA, no windows / golden comparison")
    ap.add_argument("--tolerance", type=float, default=1.0, help="widen the milestone windows by this factor")
    ap.add_argument("--max-traps", type=int, default=None, help="max distinct trap names (default golden+10, else 80)")
    ap.add_argument("--max-silenced", type=int, default=None, help="max silenced traps (default golden+8, else 40)")
    ap.add_argument("--add-milestone", action="append", default=[], metavar="NAME=SYM|0xVA[:HIT]",
                    help="extra break milestone, no expected time (an impossible one demonstrates a FAIL)")
    ap.add_argument("--analyze", metavar="RUN_DIR", help="judge an existing xemurun run dir instead of running")
    ap.add_argument("--record-golden", metavar="DIR", help="store goldens (shots, traps) from a smoke dir "
                    "(build/smoke/<ts>_<profile>) or, with --profile, from an xemurun run dir")
    ap.add_argument("--merge-traps", action="store_true", help="with --record-golden: keep the stored shots and times, "
                    "only add this run's trap names (a legitimate new trap, or a trap that is flaky near a milestone)")
    ap.add_argument("--dry-run", action="store_true", help="print the xemurun command and exit")
    ap.add_argument("--quiet", action="store_true")
    a = ap.parse_args(argv)

    # --record-golden DIR (a smoke dir) needs no emulator: reuse its report
    if a.record_golden and os.path.isfile(os.path.join(a.record_golden, "report.json")):
        rep = json.load(open(os.path.join(a.record_golden, "report.json")))
        # a run whose only failure is NEW traps (a legitimately newly reached feature) may become the golden
        only_new_traps = rep["verdict"] == "FAIL" and rep.get("fails") and all(
            re.match(r"\d+ NEW trap", f) for f in rep["fails"])
        if rep["verdict"] != "PASS" and not only_new_traps:
            print(f"refusing to record goldens from a {rep['verdict']} run", file=sys.stderr)
            return 2
        gd, n = record_golden(a, rep, rep["traps"]["names"], rep["traps"]["silenced"], rep["profile"],
                              rep["xemurun"]["run_dir"])
        print(f"recorded {n} golden shot(s) + golden.json (traps {len(rep['traps']['names'])}) in "
              f"{os.path.relpath(gd, ROOT)}")
        return 0
    if a.record_golden and os.path.isfile(os.path.join(a.record_golden, "run.log")) and not a.analyze:
        a.analyze = a.record_golden               # an xemurun run dir: judge it offline, then record from it
    if not a.profile:
        ap.error("--profile is required")
    prof = dict(PROFILES[a.profile])
    prof["milestones"] = list(prof["milestones"]) + [parse_extra(s) for s in a.add_milestone]
    mode = "original" if a.original else "ours"

    link, names = None, []
    if not a.original:
        link = os.path.abspath(a.link) if a.link else latest_link()
        if a.build and link:
            r = subprocess.run([sys.executable, os.path.join(HERE, "mvplink.py"), "--out", link], cwd=ROOT,
                               timeout=4000)
            if r.returncode:
                print("INFRA: mvplink failed", file=sys.stderr)
                return 2
        if not link or not os.path.isfile(os.path.join(link, "default.map")):
            print(f"INFRA: no link dir with default.xbe/default.map ({link}); pass --link", file=sys.stderr)
            return 2
        names = parse_map(os.path.join(link, "default.map"))
    specs = {}
    for m in prof["milestones"]:
        if m["kind"] != "break":
            continue
        if a.original:
            if not m["va"]:
                print(f"INFRA: milestone {m['name']} has no original VA", file=sys.stderr)
                return 2
            specs[m["name"]] = f"0x{m['va']:X}"
        else:
            specs[m["name"]] = m["sym"] if m["sym"].lower().startswith("0x") else resolve_symbol(names, m["sym"])
    ms_by_name = {m["name"]: m for m in prof["milestones"]}
    # xemurun names the run dir after the image it boots; a plain .xiso run of the original uses its default image
    # stem (b3_mvp), as in every earlier original run
    stem = "b3_mvp" if a.original else os.path.splitext(os.path.basename(a.xiso))[0]
    golden_dir = os.path.join(GOLDEN, a.profile)

    ts = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    outdir = os.path.join(SMOKE, f"{ts}_{a.profile}" + ("_orig" if a.original else ""))
    cmd, timeout = build_command(a, prof, prof["milestones"], link, specs)
    if a.dry_run:
        print(" ".join(f'"{c}"' if " " in c or "@" in c else c for c in cmd))
        return 0
    os.makedirs(outdir, exist_ok=True)
    t_begin = time.time()
    an = Analyzer(prof["milestones"], specs)

    if a.analyze:
        run_dir = os.path.abspath(a.analyze)
        try:
            with open(os.path.join(run_dir, "run.log"), encoding="utf-8", errors="replace") as f:
                for ln in f:
                    an.feed(ln)
        except OSError as e:
            print(f"INFRA: cannot read {run_dir}/run.log: {e}", file=sys.stderr)
            return 2
        rc, killed, infra = None, None, None
    else:
        for need in (a.xiso if not a.original else ORIG_XISO, a.hdd, keys_file_for(prof)):
            if not os.path.isfile(need):
                print(f"INFRA: missing input {need}", file=sys.stderr)
                return 2
        if not a.quiet:
            print(f"smoke test {a.profile} ({mode}) -> {os.path.relpath(outdir, ROOT)}; xemurun timeout {timeout:.0f}s",
                  flush=True)
        rc, run_dir, killed, infra = run_emulator(cmd, timeout, outdir, an, prof, stem, ms_by_name, not a.quiet)
        if infra or run_dir is None or an.lines == 0:
            tail = ""
            try:
                tail = open(os.path.join(outdir, "xemurun.out"), encoding="utf-8", errors="replace").read()[-800:]
            except OSError:
                pass
            print(f"INFRA: {infra or 'no run.log from xemurun'} (rc={rc})\n{tail}", file=sys.stderr)
            return 2
        err = open(os.path.join(outdir, "xemurun.out"), encoding="utf-8", errors="replace").read()
        if rc not in (0, 3, 4, None) and not killed and (an.lines < 5 or "Traceback" in err):
            print(f"INFRA: xemurun failed (rc={rc}):\n{err[-800:]}", file=sys.stderr)
            return 2

    rep = evaluate(a, prof, an, rc, killed, infra, run_dir, golden_dir)
    rep.update(profile=a.profile, mode=mode, desc=prof["desc"], started=ts,
               wall_s=round(time.time() - t_begin, 1), xiso=a.xiso if not a.original else ORIG_XISO,
               link=os.path.relpath(link, ROOT) if link else None,
               xbe_sha1=sha1(os.path.join(link, "default.xbe")) if link else None, port=a.port,
               command=cmd)
    shot_dir = os.path.join(outdir, "shots")
    os.makedirs(shot_dir, exist_ok=True)
    for s in rep["shots"]:
        if s.get("png") and os.path.isfile(os.path.join(ROOT, s["png"])):
            dst = os.path.join(shot_dir, s["name"] + os.path.splitext(s["png"])[1])
            shutil.copyfile(os.path.join(ROOT, s["png"]), dst)
    json.dump(rep, open(os.path.join(outdir, "report.json"), "w"), indent=1)
    text = table(rep, a.profile, mode)
    open(os.path.join(outdir, "summary.txt"), "w", encoding="utf-8").write(text + "\n")
    print(text)
    print(f"report: {os.path.relpath(outdir, ROOT)}/report.json")
    if a.record_golden:                       # an xemurun run dir (offline judge): record only from a PASS
        if rep["verdict"] != "PASS":
            print(f"not recording goldens from a {rep['verdict']} run", file=sys.stderr)
            return 1
        gd, n = record_golden(a, rep, rep["traps"]["names"], rep["traps"]["silenced"], a.profile,
                              rep["xemurun"]["run_dir"])
        print(f"recorded {n} golden shot(s) + golden.json in {os.path.relpath(gd, ROOT)}")
    return 0 if rep["verdict"] == "PASS" else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        print("interrupted", file=sys.stderr)
        sys.exit(2)
