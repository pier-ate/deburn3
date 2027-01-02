"""porttest: one command that checks the PC port (deburn3) against the original (xemu) and against itself.

docs/research/port-testing.md is the guide; config/porttest/scenes.toml holds the scenes, their port scripts
($B3_TESTSCRIPT, port/platform/testscript.cpp), the xemu macros and the compare settings.

usage:
  python tools/porttest.py list
  python tools/porttest.py run [--quick|--full] [--scene S ..] [--against baseline|xemu|both|none] [--exe E]
                               [--jobs N] [--gfx vulkan|d3d11|headless] [--tag T] [--no-report]
  python tools/porttest.py baseline [--quick|--full] [--scene S ..] [--exe E]   # record the port's own references
  python tools/porttest.py check [...]               # = run --against baseline (regressions)
  python tools/porttest.py xemu [--quick|--full] [--scene S ..] [--jobs 2] [--port 1341]   # the original's references
  python tools/porttest.py determinism [--scene S ..]  # each scene twice, same build: shots + state must agree
  python tools/porttest.py options [--scene S ..] [--option NAME ..]   # option off vs on: game state must agree
  python tools/porttest.py movies [--movie NAME ..] [--exe E]   # the port's XMV playback vs FFmpeg's decode
  python tools/porttest.py timing [--scene S] [--real] [--exe E]   # frame-time statistics ($B3_FRAMETIME) + hitches
  python tools/porttest.py pacing [--selftest] [--rates R,..]   # real clock + VSync: FRAME RATE alphas on the grid
                                     # (--no-seed on any command: runs neither read nor grow build/port/cache_seed)
  python tools/porttest.py compare DIR_A DIR_B       # two finished scene run directories (shots + state)
  python tools/porttest.py unlock [--against none|xemu|both] [--exe E]   # the unlocked profile (port / original)
  python tools/porttest.py saves [--exe E]            # save safety: save, quit, reload; damaged slot files refused

Every run: muted (B3_AUDIO=null), a fresh copy of its HDD, its own B3_CACHE, the virtual clock and the
deterministic aids (B3_DVDSYNC, B3_AUDIO_NULLSYNC, B3_FIXEDTIME), a frame cap, a hard wall-clock timeout and a
hang check (the log stops growing). Outputs: build/porttest/runs/<stamp>_<tag>/<scene>/ (err.log, shots, the
expanded script), build/porttest/report/index.html + summary.json. Exit code: 0 all PASS / EXACT / CLOSE / KNOWN /
SKIP, 1 any FAIL, 2 infrastructure error.
"""
import argparse
import concurrent.futures as cf
import datetime as dt
import glob
import html
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import threading
import time
import tomllib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
CONFIG = os.path.join(ROOT, "config", "porttest", "scenes.toml")


def input_dir(*p):
    """A run input under build/ (the extracted disc, the pinned saves, the references): this tree's own, else the
    main checkout's (a git worktree reads them there, read-only; repo_paths.INPUT_ROOT)."""
    own = os.path.join(ROOT, *p)
    if os.path.exists(own):
        return own
    main = os.path.join(repo_paths.INPUT_ROOT, *p)
    return main if os.path.exists(main) else own


OUT = os.path.join(ROOT, "build", "porttest")
RUNS = os.path.join(OUT, "runs")
REFS_OWN = os.path.join(OUT, "refs")                    # `baseline` writes here (never into another checkout)
REFS = input_dir("build", "porttest", "refs")           # comparisons read here
REPORT = os.path.join(OUT, "report")
PORT_DIR = os.path.join(ROOT, "build", "port")
DISC = input_dir("build", "port", "run", "disc")
DEFAULT_EXE = os.path.join(PORT_DIR, "deburn3.exe")
XEMURUN = os.path.join(ROOT, "tools", "xemurun.py")
XISO = "C:/Tools/b3.xiso"
PRINT_LOCK = threading.Lock()


def say(*a):
    with PRINT_LOCK:
        print(*a, flush=True)


def rel(p):
    try:
        return os.path.relpath(p, ROOT).replace("\\", "/")
    except ValueError:
        return p


# ---------------------------------------------------------------------------------------------------- config

def load_config(path=CONFIG):
    with open(path, "rb") as f:
        cfg = tomllib.load(f)
    cfg.setdefault("settings", {})
    cfg.setdefault("macros", {})
    cfg.setdefault("compare", {})
    cfg.setdefault("options", {})
    cfg.setdefault("movies", {})
    cfg.setdefault("known_state", [])
    names = set()
    for s in cfg.get("scene", []):
        if s["name"] in names:
            raise SystemExit(f"scenes.toml: scene {s['name']} twice")
        names.add(s["name"])
        s.setdefault("suite", ["full"])
        s.setdefault("pads", 1)
        s.setdefault("hdd", "")
        s.setdefault("env", {})
        s.setdefault("masks", {})
        s.setdefault("known", {})
        s.setdefault("xemu_known", {})
        s.setdefault("xemu_masks", {})
    return cfg


def expand_script(text, macros, depth=0):
    """`use <macro>` lines replaced by the macro's lines (recursively)."""
    if depth > 8:
        raise SystemExit("scenes.toml: macros nest too deep")
    out = []
    for line in text.splitlines():
        m = re.match(r"\s*use\s+(\S+)\s*(?:#.*)?$", line)
        if m:
            if m.group(1) not in macros:
                raise SystemExit(f"scenes.toml: unknown macro {m.group(1)}")
            out.append(f"# --- use {m.group(1)}")
            out.extend(expand_script(macros[m.group(1)], macros, depth + 1))
            out.append(f"# --- end {m.group(1)}")
        else:
            out.append(line.rstrip())
    return out


def pick_scenes(cfg, args):
    scenes = cfg.get("scene", [])
    if getattr(args, "scene", None):
        want = []
        for n in args.scene:
            hit = [s for s in scenes if s["name"] == n] or [s for s in scenes if n in s["name"]]
            if not hit:
                raise SystemExit(f"no scene {n!r} (porttest.py list)")
            want += [h for h in hit if h not in want]
        return want
    suite = "full" if getattr(args, "full", False) else "quick"
    return [s for s in scenes if suite in s["suite"]]


def script_shots(lines):
    """[(name, n)] of the script's `shot` commands."""
    out = []
    for ln in lines:
        t = ln.split("#")[0].split()
        if t and t[0] == "shot" and len(t) >= 2:
            out.append((t[1], int(t[2], 0) if len(t) > 2 else 1))
    return out


# ---------------------------------------------------------------------------------------------------- port runs

def hdd_source(spec):
    if not spec:
        return None
    p = spec if os.path.isabs(spec) else input_dir(*spec.split("/"))
    if not os.path.isdir(p):
        raise SystemExit(f"HDD source {spec} not found (see port-testing.md: `porttest.py init` copies the saves)")
    return p


SHOW = {"on": False}         # --show (and `pacing`, `timing --real`, which measure real presents): a visible window


def port_env(cfg, scene, rundir, gfx, extra_env=None, real_clock=False):
    st = cfg["settings"]
    env = dict(os.environ)
    for k in list(env):
        if k.startswith("B3_") and not k.startswith("B3_WGSL_") and k not in ("B3_SRC_ROOT", "B3_INPUT_ROOT"):
            del env[k]          # nothing inherited from the caller's shell changes a test run
    env.update({
        "B3_XBE": repo_paths.orig("default.xbe"),
        "B3_DVD": DISC,
        "B3_HDD": os.path.join(rundir, "hdd"),
        "B3_CACHE": os.path.join(rundir, "cache"),
        "B3_GFX": gfx,
        "B3_WINDOW_HIDDEN": "0" if SHOW["on"] else "1",     # no window on the user's desktop, no focus taken (--show)
        "SDL_WINDOW_ACTIVATE_WHEN_SHOWN": "0",              # executables older than B3_WINDOW_HIDDEN: at least no focus
        "B3_AUDIO": "null",
        "B3_VSYNC": "0",
        "B3_HANGDUMP": str(st.get("hangdump_s", 20)),
        "B3_TESTSCRIPT": os.path.join(rundir, "script.txt"),
        "B3_FRAMES": str(scene.get("frame_cap", st.get("frame_cap", 40000))),
        "B3_PADS": str(scene["pads"]),
        "B3_XMV_FRAMES": str(scene.get("xmv_frames", st.get("xmv_frames", 90))),
        "B3_STATELOG": str(st.get("statelog", 60)),
        "B3_EVENTS": "1",
        "B3_INI": "",
    })
    # (mm1) the main menu's layout: 1 = the original's five rows, which the scenes compared with the original (and
    # their baselines) drive; 0 = the port's own menu, which players always get, scene `classic_menu = 0`
    # (pc-port.md "MULTIPLAYER: LOCAL / ONLINE (the merged main menu)")
    env["B3_CLASSIC_MENU"] = str(int(scene.get("classic_menu", st.get("classic_menu", 1))))
    if not real_clock:
        # B3_CRASHSEED=0 (agent 50): the flow cameras' variant BeginRollingStart 0x169390 draws at every race start, as the
        # original's with the xemu_crash_seed0 code patch (the race intros' fly-by); port-testing.md "Synchronised
        # intros, turntables and movies"
        env.update({"B3_FPS": "0", "B3_VCLOCK": "1", "B3_DVDSYNC": "1", "B3_AUDIO_NULLSYNC": "1",
                    "B3_FIXEDTIME": "1", "B3_CRASHSEED": "0"})
    for k, v in scene["env"].items():
        env[k] = str(v)
    for k, v in (extra_env or {}).items():
        if v is None:
            env.pop(k, None)
        else:
            env[k] = str(v)
    if not SEED["on"]:
        env["B3_CACHE_SEED"] = "0"
    if env.get("B3_XMV_FRAMES") in ("", "0", "none"):
        env.pop("B3_XMV_FRAMES", None)
    return env


SEED = {"on": True}          # --no-seed: runs neither read nor grow the exe's cache_seed
SEED_LOCK = threading.Lock()


def merge_seed(cache, seed):
    """A passing run's new pipelines into the cache seed next to the executable (shadercache.h ShaderSeedDir): the
    vk_pipelist.txt lines whose two shaders' .spv exist, and those .spv files. Later runs (and a first launch) on a
    fresh cache then prewarm them at start-up instead of compiling shaders and pipelines in the scenes' first frames.
    Returns the number of lines added. Delete the folder to reset it (lines of shaders a newer build no longer makes
    are only built in vain at start-up)."""
    lst = os.path.join(cache, "vk_pipelist.txt")
    if not os.path.exists(lst):
        return 0
    with SEED_LOCK:
        os.makedirs(seed, exist_ok=True)
        slst = os.path.join(seed, "vk_pipelist.txt")
        have = set()
        if os.path.exists(slst):
            with open(slst, encoding="ascii", errors="replace") as f:
                have = {ln.rstrip("\r\n") for ln in f}
        new = []
        with open(lst, encoding="ascii", errors="replace") as f:
            for line in f:
                line = line.rstrip("\r\n")
                parts = line.split()
                if len(parts) < 8 or parts[0] != "p1" or line in have:
                    continue
                ok = True
                for name in parts[2:4]:
                    dst = os.path.join(seed, name + ".spv")
                    src = os.path.join(cache, name + ".spv")
                    if os.path.exists(dst):
                        continue
                    if not os.path.exists(src):
                        ok = False
                        break
                    tmp = f"{dst}.{os.getpid()}.tmp"
                    shutil.copyfile(src, tmp)
                    os.replace(tmp, dst)
                if ok:
                    new.append(line)
                    have.add(line)
        if new:
            with open(slst, "a", encoding="ascii", newline="\n") as f:
                f.write("".join(ln + "\n" for ln in new))
    return len(new)


def port_command(exe, env, rundir):
    """The command line of one port run: the exe itself, or for the web build (tools/webbuild.py, `--exe
    build/web/deburn3.js`) Node.js running it. Emscripten's file system under Node (NODERAWFS) takes POSIX paths, so
    the environment's absolute Windows paths become drive-relative ones (`D:\\x\\y` -> `/x/y`, resolved by Node on
    the working directory's drive, which must be the same). On Windows a program without an extension is the Linux build
    (port/linux/README.md): it runs in WSL, with its B3_ variables and their paths as Linux sees them."""
    if sys.platform == "win32" and not os.path.splitext(exe)[1]:
        def there(v):
            return "/mnt/" + v[0].lower() + v[2:].replace("\\", "/") if re.match(r"^[A-Za-z]:[\\/]", v) else v
        pairs = [f"{k}={there(v)}" for k, v in env.items() if k.startswith("B3_")]
        return ["wsl", "-e", "env", "-C", there(os.path.abspath(rundir)), *pairs, "timeout", "-k", "5", "1200", there(os.path.abspath(exe))], env
    if not exe.endswith(".js"):
        return [exe], env
    import webbuild
    drive = os.path.splitdrive(os.path.abspath(rundir))[0].lower()
    env = dict(env)
    for k, v in env.items():
        if k.startswith("B3_") and re.match(r"^[A-Za-z]:[\\/]", v or ""):
            if os.path.splitdrive(v)[0].lower() != drive:
                raise SystemExit(f"web build runs need {k} on the run folder's drive ({drive}): {v}")
            env[k] = os.path.splitdrive(v)[1].replace("\\", "/")
    node = os.environ.get("B3_NODE") or webbuild.node_exe()
    return [node, os.path.abspath(exe)], env


def run_port(cfg, scene, rundir, exe, gfx="vulkan", extra_env=None, real_clock=False, script_extra=None, files=None,
             on_start=None):
    """One scene run of the port. Returns the result dict (also written to result.json). `files`: {name: source}
    copied into the run directory (the port's working directory) before the start. `on_start`: called with the Popen."""
    st = cfg["settings"]
    if os.path.exists(rundir):
        shutil.rmtree(rundir)
    os.makedirs(rundir)
    for name, src in (files or {}).items():
        shutil.copy2(src, os.path.join(rundir, name))
    src = hdd_source(scene["hdd"])
    if src:
        shutil.copytree(src, os.path.join(rundir, "hdd"))
    else:
        os.makedirs(os.path.join(rundir, "hdd"))
    lines = expand_script(scene["script"], cfg["macros"]) + (script_extra or [])
    with open(os.path.join(rundir, "script.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    env = port_env(cfg, scene, rundir, gfx, extra_env, real_clock)
    timeout = scene.get("timeout_s", st.get("timeout_s", 300))
    hang = st.get("hang_s", 45)
    err_path = os.path.join(rundir, "err.log")
    t0 = time.time()
    status = None
    with open(err_path, "wb") as err, open(os.path.join(rundir, "out.log"), "wb") as out:
        cmd, env = port_command(exe, env, rundir)
        p = subprocess.Popen(cmd, cwd=rundir, env=env, stdout=out, stderr=err,
                             creationflags=getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0))
        if on_start:
            on_start(p)
        last_size, last_grow = 0, time.time()
        while True:
            try:
                p.wait(timeout=1.0)
                break
            except subprocess.TimeoutExpired:
                pass
            now = time.time()
            size = os.path.getsize(err_path)
            if size != last_size:
                last_size, last_grow = size, now
            if now - t0 > timeout:
                status = "TIMEOUT"
            elif now - last_grow > hang:
                status = "HANG"
            if status:
                subprocess.run(["taskkill", "/T", "/F", "/PID", str(p.pid)], capture_output=True)
                try:
                    p.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    pass
                break
    res = parse_port_log(err_path)
    res.update(scene=scene["name"], dir=rundir, exit=p.returncode, seconds=round(time.time() - t0, 1),
               exe=rel(exe), gfx=gfx)
    if status is None:
        if res["crash"]:
            status = "CRASH"
        elif res["script_fail"]:
            status = "SCRIPT-FAIL"
        elif res["traps"] and p.returncode:
            status = "TRAP"
        elif res["crash"]:
            status = "CRASH"
        elif p.returncode == 0 and res["script_done"]:
            status = "PASS"
        elif p.returncode == 0:
            status = "FRAME-CAP"     # B3_FRAMES reached before the script ended
        else:
            status = f"EXIT-{p.returncode & 0xFFFFFFFF:X}"
    res["status"] = status
    if status == "PASS" and gfx == "vulkan" and SEED["on"]:
        res["seeded"] = merge_seed(os.path.join(rundir, "cache"), os.path.join(os.path.dirname(exe), "cache_seed"))
    shutil.rmtree(os.path.join(rundir, "cache"), ignore_errors=True)   # shader cache: big, rebuilt per run
    with open(os.path.join(rundir, "result.json"), "w", encoding="utf-8") as f:
        json.dump(res, f, indent=1)
    return res


RX_STATE = re.compile(r"deburn3: state frame (\d+) steps (-?\d+) time ([\d.]+) hash (\w+) cars (\d+) traffic (\d+) "
                      r"parts (\w+) (\w+) (\w+) car0 (\S+) (\S+) (\S+) extra (\w+) (\d+) ui (\w+) (\d+) widgets (\w+)")
RX_FESTATE = re.compile(r"deburn3: festate frame (\d+) steps (-?\d+) screen (\w+) flow (\w+) cars (\d+) (\w+) "
                        r"ui (\w+) (\d+) widgets (\w+) time ([\d.]+)")
RX_MARK = re.compile(r"deburn3: script mark (\S+) frame (\d+)")
RX_SHOT = re.compile(r"deburn3: wrote (shot_\S+\.png) frame (\d+)")
RX_EVENT = re.compile(r"deburn3: event frame (\d+) (.*)")
RX_HASH = re.compile(r"deburn3: script hash (\S+) (\w+) frame (\d+)")


def parse_port_log(path):
    res = {"marks": [], "shots": {}, "states": [], "events": [], "hashes": {}, "script_fail": None,
           "script_done": False, "crash": None, "traps": [], "frames": 0}
    if not os.path.exists(path):
        return res
    mark = "start"
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.rstrip()
            if "deburn3: script mark" in line:
                m = RX_MARK.search(line)
                if m:
                    mark = m.group(1)
                    res["marks"].append([mark, int(m.group(2))])
                continue
            m = RX_STATE.search(line)
            if m:
                g = m.groups()
                res["states"].append({"kind": "race", "mark": mark, "frame": int(g[0]), "steps": int(g[1]),
                                      "key": f"t{float(g[2]):.3f}", "time": float(g[2]),
                                      "f": {"cam": g[6], "cars": g[7], "traffic": g[8], "pos": " ".join(g[9:12]),
                                            "extra": g[12] + "/" + g[13], "ui": g[14] + "/" + g[15],
                                            "widgets": g[16], "ntraffic": g[5]}})
                continue
            m = RX_FESTATE.search(line)
            if m:
                g = list(m.groups())
                # a screen the port allocates (PC SETTINGS: heap) has no stable address across builds
                if not 0x559390 <= int(g[2], 16) < 0x569390 and int(g[2], 16):
                    g[2] = "heap"
                res["states"].append({"kind": "fe", "mark": mark, "frame": int(g[0]), "steps": int(g[1]),
                                      "key": f"s{g[1]}", "time": float(g[9]),
                                      "f": {"screen": g[2], "flow": g[3], "lobby": g[4] + "/" + g[5],
                                            "ui": g[6] + "/" + g[7], "widgets": g[8]}})
                continue
            m = RX_SHOT.search(line)
            if m:
                res["shots"][m.group(1)] = int(m.group(2))
                continue
            m = RX_EVENT.search(line)
            if m:
                res["events"].append([int(m.group(1)), m.group(2)])
                continue
            m = RX_HASH.search(line)
            if m:
                res["hashes"][f"{mark}:{m.group(1)}"] = m.group(2)
                continue
            if "script FAIL" in line:
                res["script_fail"] = line.split("deburn3: ", 1)[-1]
            elif "deburn3: script done" in line:
                res["script_done"] = True
            elif "TRAP" in line and len(res["traps"]) < 20:
                res["traps"].append(line.strip())
            elif re.search(r"deburn3: CRASH:|crash report|unhandled exception|EXCEPTION_|HANG watchdog", line, re.I):
                res["crash"] = res["crash"] or line.strip()
            m = re.search(r"deburn3: exiting after frame (\d+)", line)
            if m:
                res["frames"] = int(m.group(1))
    return res


def run_many(cfg, scenes, base, exe, jobs, gfx, extra_env=None, label=""):
    os.makedirs(base, exist_ok=True)
    results = {}

    def one(s):
        say(f"  [{label or 'port'}] {s['name']} ...")
        r = run_port(cfg, s, os.path.join(base, s["name"]), exe, gfx, extra_env)
        say(f"  [{label or 'port'}] {s['name']}: {r['status']} ({r['seconds']} s, {r['frames']} frames"
            + (f"; {r['script_fail']}" if r["script_fail"] else "") + (f"; {r['crash']}" if r["crash"] else "")
            + (f"; {r['traps'][0]}" if r["traps"] else "") + ")")
        return r
    with cf.ThreadPoolExecutor(max_workers=max(1, jobs)) as ex:
        for r in ex.map(one, scenes):
            results[r["scene"]] = r
    return results


# ---------------------------------------------------------------------------------------------------- images

def _np():
    import numpy as np
    from PIL import Image
    return np, Image


def load_img(path, kind="port", size=(640, 480)):
    """RGB uint8 array at `size`. xemu window captures are cropped to the guest picture first (borders and the
    title bar: the client area holds the 4:3 picture fitted and centred)."""
    np, Image = _np()
    im = Image.open(path).convert("RGB")
    if kind == "xemu":
        w, h = im.size
        cl, ct, cr, cb = 8, 31, 8, 8                 # Windows 11 frame of the xemu window (PrintWindow)
        cw, ch = w - cl - cr, h - ct - cb
        sc = min(cw / 640, ch / 480)
        iw, ih = int(round(640 * sc)), int(round(480 * sc))
        x0, y0 = cl + (cw - iw) // 2, ct + (ch - ih) // 2
        im = im.crop((x0, y0, x0 + iw, y0 + ih))
    if im.size != size:
        im = im.resize(size, Image.BILINEAR if kind == "xemu" else Image.BOX)
    return np.asarray(im, dtype=np.uint8)


def apply_masks(a, masks):
    for x, y, w, h in masks or []:
        a[y:y + h, x:x + w] = 0
    return a


def img_metrics(a, b, tol):
    np, _ = _np()
    d = np.abs(a.astype(np.int16) - b.astype(np.int16))
    mad = float(d.mean())
    over = float((d.max(axis=2) > tol).mean())
    h, w = d.shape[:2]
    tile = 0.0
    for y in range(0, h, 64):
        for x in range(0, w, 64):
            t = float(d[y:y + 64, x:x + 64].mean())
            tile = max(tile, t)
    return {"mad": round(mad, 3), "over": round(over, 4), "tile": round(tile, 2), "exact": bool(d.max() == 0)}


def shot_files(d, name, prefix="shot_"):
    one = os.path.join(d, f"{prefix}{name}.png")
    many = sorted(glob.glob(os.path.join(d, f"{prefix}{name}.[0-9]*.png")),
                  key=lambda p: int(p.rsplit(".", 2)[-2]))
    return ([one] if os.path.exists(one) else []) + many


def verdict(m, th):
    if m["exact"]:
        return "EXACT"
    if m["mad"] <= th["mad"] and m["over"] <= th["over"] and m["tile"] <= th["tile"]:
        return "CLOSE"
    return "FAIL"


def compare_shot(port_files, ref_files, ref_kind, masks, th, outdir, label):
    """Best pair of the two windows. Writes port / ref / diff PNGs for the report."""
    np, Image = _np()
    if not port_files:
        return {"verdict": "FAIL", "why": "no port shot"}
    if not ref_files:
        return {"verdict": "SKIP", "why": "no reference"}
    P = [apply_masks(load_img(p, "port").copy(), masks) for p in port_files]
    R = [apply_masks(load_img(r, ref_kind).copy(), masks) for r in ref_files]
    best = None
    for i, a in enumerate(P):
        for j, b in enumerate(R):
            m = img_metrics(a, b, th["tol"])
            key = (not m["exact"], m["mad"])
            if best is None or key < best[0]:
                best = (key, i, j, m)
    _, i, j, m = best
    os.makedirs(outdir, exist_ok=True)
    a, b = P[i], R[j]
    d = np.abs(a.astype(np.int16) - b.astype(np.int16)).max(axis=2)
    dimg = np.clip(d * 4, 0, 255).astype(np.uint8)
    small = (320, 240)
    paths = {}
    for nm, arr in (("port", a), ("ref", b)):
        p = os.path.join(outdir, f"{label}.{nm}.png")
        Image.fromarray(arr).resize(small, Image.BOX).save(p)
        paths[nm] = p
    p = os.path.join(outdir, f"{label}.diff.png")
    Image.fromarray(dimg, "L").resize(small, Image.BOX).save(p)
    paths["diff"] = p
    v = verdict(m, th)
    return {"verdict": v, "metrics": m, "port": rel(port_files[i]), "ref": rel(ref_files[j]),
            "pair": [i, j], "images": {k: rel(v2) for k, v2 in paths.items()}}


def thresholds(cfg, against):
    c = cfg["compare"].get(against, {})
    return {"mad": c.get("mad", 2.0), "over": c.get("over", 0.02), "tile": c.get("tile", 12.0), "tol": c.get("tol", 24)}


# ---------------------------------------------------------------------------------------------------- state

def state_index(res, known):
    idx = {}
    for s in res.get("states", []):
        idx[(s["mark"], s["kind"], s["key"])] = s
    return idx


def is_known_state(s, field, known):
    for k in known:
        if k.get("kind", s["kind"]) != s["kind"]:
            continue
        if field not in k.get("fields", [field]):
            continue
        if "max_time" in k and s["time"] > k["max_time"]:
            continue
        if "marks" in k and s["mark"] not in k["marks"]:
            continue
        return k.get("why", "known")
    return None


def compare_states(a, b, known, fields=None, kinds=None, marks=None, exclude=()):
    """Per-scene state comparison of two parsed runs. Returns {common, differ, known, only_a, only_b, first, rows}.
    kinds: only these line kinds ("race" = world-time keyed race lines, "fe" = front-end lines keyed on
    g_frameCount). Note the race line's cam / cars / traffic hashes are cumulative (cars includes the camera)."""
    ia, ib = state_index(a, known), state_index(b, known)
    if kinds:
        ia = {k: v for k, v in ia.items() if k[1] in kinds}
        ib = {k: v for k, v in ib.items() if k[1] in kinds}
    if marks:
        ia = {k: v for k, v in ia.items() if k[0] in marks}
        ib = {k: v for k, v in ib.items() if k[0] in marks}
    common = sorted(set(ia) & set(ib), key=lambda k: (ia[k]["frame"]))
    out = {"common": len(common), "differ": 0, "known": 0, "only_a": len(set(ia) - set(ib)),
           "only_b": len(set(ib) - set(ia)), "rows": []}
    for k in common:
        sa, sb = ia[k], ib[k]
        bad, kn = [], []
        for f in (fields or sa["f"].keys()):
            if f in exclude:
                continue
            va, vb = sa["f"].get(f), sb["f"].get(f)
            if f + ":count" in exclude and va and vb:     # "HASH/N" fields: only the item count N
                va, vb = va.split("/")[-1], vb.split("/")[-1]
            if va != vb:
                why = is_known_state(sa, f, known)
                (kn if why else bad).append(f)
        if bad:
            out["differ"] += 1
            if len(out["rows"]) < 12:
                out["rows"].append({"mark": k[0], "kind": k[1], "key": k[2], "fields": bad,
                                    "a": {f: sa["f"][f] for f in bad}, "b": {f: sb["f"][f] for f in bad}})
        elif kn:
            out["known"] += 1
    ha, hb = a.get("hashes", {}), b.get("hashes", {})
    out["hash_differ"] = sorted(k for k in set(ha) & set(hb) if ha[k] != hb[k])
    return out


def state_verdict(c):
    if c["common"] == 0:
        return "SKIP"
    return "FAIL" if c["differ"] or c["hash_differ"] else "EXACT"


# ---------------------------------------------------------------------------------------------------- references

def ref_dir(kind, scene):
    return os.path.join(REFS, kind, scene)


def save_baseline(res):
    d = os.path.join(REFS_OWN, "baseline", res["scene"])
    if os.path.exists(d):
        shutil.rmtree(d)
    os.makedirs(d)
    for f in glob.glob(os.path.join(res["dir"], "shot_*.png")):
        shutil.copy2(f, d)
    for f in ("err.log", "script.txt", "result.json"):
        if os.path.exists(os.path.join(res["dir"], f)):
            shutil.copy2(os.path.join(res["dir"], f), d)
    return d


def load_ref_result(kind, scene):
    p = os.path.join(ref_dir(kind, scene), "result.json")
    if not os.path.exists(p):
        return None
    with open(p, encoding="utf-8") as f:
        r = json.load(f)
    log = os.path.join(ref_dir(kind, scene), "err.log")
    if os.path.exists(log):
        r.update(parse_port_log(log))    # parsed again with the current parser
    return r


# ---------------------------------------------------------------------------------------------------- xemu

def xemu_poke_args(cfg, x):
    """[scene.xemu] pokes = [{when = "step12+0.5-40/0.5", macro = "force_finish"}, ..]: the macro's `poke` and `pin`
    lines (the port script's own, so both builds get the same writes) as tools/xemurun.py --poke / --poke-repeat.
    `when` is xemurun's [race+|stepN+]T; with -T1/PERIOD a `pin` is repeated every PERIOD s up to T1 (the original
    has no per-frame hook: a held write is a write every PERIOD s), a `poke` is written once at T."""
    out = []
    for p in x.get("pokes", []):
        # agent 51: game time too: rS[+N] (race step S, N Swaps later), rS-rS1/1 (a pin on every Swap from S to S1),
        # fN (N Swaps after the Swap of stepK's anchor), T0-T1/swap and T0-rS/swap (every Swap in a wall-clock window,
        # or until race step S): emulator.md "Game-time events"
        m = re.match(r"^((?:race\+|step\d+\+)?)(r\d+(?:\+\d+)?|f\d+|[0-9.]+)(?:-(r?[0-9.]+)/([0-9.]+|swap|step))?$",
                     p["when"])
        if not m:
            raise SystemExit(f"scenes.toml: bad xemu poke time {p['when']!r}")
        for line in expand_script(cfg["macros"][p["macro"]], cfg["macros"]):
            t = line.split("#", 1)[0].split()
            if len(t) != 3 or t[0] not in ("poke", "pin"):
                continue
            va, _, size = t[1].partition("/")
            mem = f"{int(va, 16):#x}/{size or 4}"
            val = int(t[2], 0)
            if t[0] == "pin" and m.group(3):
                out += ["--poke-repeat", f"{m.group(1)}{m.group(2)}-{m.group(3)}/{m.group(4)}:{mem}={val:#x}"]
            else:
                out += ["--poke", f"{m.group(1)}{m.group(2)}:{mem}={val:#x}"]
    return out


def xemu_capture(cfg, scene, port, outdir, keep_hdd=None):
    x = scene.get("xemu")
    if not x:
        return {"scene": scene["name"], "status": "NO-MACRO"}
    keys = os.path.join(ROOT, x["keys"])
    hdd = x.get("hdd", "C:/Tools/xemu/hdd_macro_base.qcow2")
    if not os.path.isabs(hdd):
        hdd = input_dir(*hdd.split("/"))           # a worktree reads the main checkout's image (read only: copied)
    if not os.path.exists(hdd):
        return {"scene": scene["name"], "status": "NO-HDD", "why": f"{hdd} missing (porttest.py unlock --against xemu)"}
    args = [sys.executable, XEMURUN, XISO, "--keys-file", keys, "--hdd", hdd,
            "--port", str(port), "--timeout", str(x.get("timeout_s", 300)), "--no-key-shots", "--sample", "100000",
            "--stop-after-shots" if not keep_hdd else "--macro-then-stop"]
    for name, when in x.get("shots", {}).items():
        args += ["--shot-at", f"{when}:{name}"]
    for name, spec in x.get("halt_shots", {}).items():   # frame-exact, the guest halted (xemurun --halt-shot)
        args += ["--halt-shot", f"{spec}:{name}"]
    args += xemu_poke_args(cfg, x)
    if keep_hdd:
        args += ["--keep-hdd", keep_hdd]
    for extra in x.get("args", []):
        args.append(extra)
    os.makedirs(outdir, exist_ok=True)
    log = os.path.join(outdir, "xemurun.out")
    t0 = time.time()
    with open(log, "w", encoding="utf-8") as f:
        p = subprocess.Popen(args, cwd=ROOT, stdout=f, stderr=subprocess.STDOUT)
        try:
            p.wait(timeout=x.get("timeout_s", 300) + 90)
        except subprocess.TimeoutExpired:
            subprocess.run(["taskkill", "/T", "/F", "/PID", str(p.pid)], capture_output=True)
    text = open(log, encoding="utf-8", errors="replace").read()
    got = {}
    for m in re.finditer(r"NAMED SHOT (\S+) (\S+\.png)", text):
        got[m.group(1)] = os.path.join(ROOT, m.group(2))
    d = os.path.join(REFS_OWN, "xemu", scene["name"])
    if os.path.exists(d):
        shutil.rmtree(d)
    os.makedirs(d)
    from PIL import Image
    for nm, src in got.items():   # normalised to 640x480 guest pictures (the window chrome cropped)
        if os.path.exists(src):
            np_img = load_img(src, "xemu")
            Image.fromarray(np_img).save(os.path.join(d, f"shot_{nm}.png"))
    stalled = "MACRO STALLED" in text
    want = sum(int(w.split("/")[1]) if "/" in w.split(":")[0] else 1 for w in
               [f"{v}:{k}" for k, v in x.get("shots", {}).items()]) + len(x.get("halt_shots", {}))
    status = "PASS" if len(got) >= want else ("STALLED" if stalled else "INCOMPLETE")
    res = {"scene": scene["name"], "status": status, "shots": sorted(got), "seconds": round(time.time() - t0, 1),
           "log": rel(log), "made": dt.datetime.now().isoformat(timespec="seconds")}
    with open(os.path.join(d, "result.json"), "w", encoding="utf-8") as f:
        json.dump(res, f, indent=1)
    return res


# ---------------------------------------------------------------------------------------------------- report

def compare_run(cfg, results, against, outdir):
    """Shot + state verdicts of every scene against `against` (baseline|xemu)."""
    rows = []
    known_state = cfg["known_state"]
    for name, r in results.items():
        scene = next(s for s in cfg["scene"] if s["name"] == name)
        lines = expand_script(scene["script"], cfg["macros"])
        ref = ref_dir(against, name)
        th = thresholds(cfg, against)
        masks_all = scene["masks"] if against == "baseline" else {**scene["masks"], **scene["xemu_masks"]}
        known = scene["known"] if against == "baseline" else {**scene["known"], **scene["xemu_known"]}
        xshots = set((scene.get("xemu") or {}).get("shots", {}).keys()) | \
            set((scene.get("xemu") or {}).get("halt_shots", {}).keys())
        for shot, _n in script_shots(lines):
            if against == "xemu" and shot not in xshots:
                continue
            pf = shot_files(r["dir"], shot)
            rf = shot_files(ref, shot) if os.path.isdir(ref) else []
            sth = th
            if against == "xemu" and shot in scene.get("xemu_thresholds", {}):
                # (agent 50) a shot synchronised with the original whose renderer differences exceed [compare.xemu]
                # (the 3D intros: motion blur, the car's reflection); the reason is in the scene's comment
                sth = {**th, **{k: v for k, v in scene["xemu_thresholds"][shot].items() if k in th}}
            c = compare_shot(pf, rf, "port", masks_all.get(shot, []) + masks_all.get("*", []), sth,
                             os.path.join(outdir, "img", against, name), shot)
            if c["verdict"] == "FAIL" and (shot in known or "*" in known):
                c["verdict"], c["why"] = "KNOWN", known.get(shot) or known.get("*")
            if r["status"] != "PASS" and not pf:
                c["verdict"], c["why"] = "FAIL", f"run {r['status']}"
            rows.append({"scene": name, "shot": shot, "against": against, **c})
        if against == "baseline":
            b = load_ref_result("baseline", name)
            if b:
                # (a baseline from another build: fields holding the port's own code / heap addresses differ by
                # build, `state_exclude` in [compare.baseline])
                sc = compare_states(b, r, known_state,
                                    exclude=cfg["compare"].get("baseline", {}).get("state_exclude", []))
                rows.append({"scene": name, "shot": "(state)", "against": against, "verdict": state_verdict(sc),
                             "state": sc})
    return rows


def write_report(summary, rows, path=REPORT):
    os.makedirs(path, exist_ok=True)
    with open(os.path.join(path, "summary.json"), "w", encoding="utf-8") as f:
        json.dump({"summary": summary, "rows": rows}, f, indent=1)
    color = {"EXACT": "#2a7", "CLOSE": "#7a2", "KNOWN": "#888", "SKIP": "#aaa", "FAIL": "#c33", "PASS": "#2a7"}
    h = ["<!DOCTYPE html><html><head><meta charset='utf-8'><title>porttest report</title><style>",
         "body{font:13px sans-serif;background:#111;color:#ddd}td,th{padding:3px 6px;vertical-align:top}",
         "table{border-collapse:collapse}tr{border-bottom:1px solid #333}img{width:320px;height:240px;display:block}",
         ".v{font-weight:bold;padding:2px 6px;border-radius:3px;color:#fff}code{color:#ccc}</style></head><body>",
         f"<h1>porttest {html.escape(summary.get('stamp', ''))}</h1>",
         "<p>" + html.escape(json.dumps({k: v for k, v in summary.items() if k != 'runs'})) + "</p>",
         "<h2>Runs</h2><table><tr><th>scene</th><th>status</th><th>seconds</th><th>frames</th><th>notes</th></tr>"]
    for n, r in summary.get("runs", {}).items():
        h.append(f"<tr><td>{html.escape(n)}</td><td><span class='v' style='background:"
                 f"{color.get(r['status'], '#c33')}'>{html.escape(r['status'])}</span></td><td>{r['seconds']}</td>"
                 f"<td>{r['frames']}</td><td><code>{html.escape(str(r.get('script_fail') or r.get('crash') or ''))}"
                 f"</code></td></tr>")
    h.append("</table><h2>Shots and state</h2><table><tr><th>scene / shot</th><th>verdict</th><th>port</th>"
             "<th>reference</th><th>difference x4</th></tr>")
    base = os.path.abspath(path)
    for r in rows:
        v = r["verdict"]
        info = r.get("metrics") or r.get("state") or {}
        if "state" in r:
            info = {k: r["state"][k] for k in ("common", "differ", "known", "only_a", "only_b", "hash_differ")}
            info["first"] = r["state"]["rows"][:3]
        txt = html.escape(json.dumps(info))
        if r.get("why"):
            txt += "<br>" + html.escape(r["why"])
        imgs = r.get("images") or {}
        cells = "".join(f"<td>{'<img src=' + repr(os.path.relpath(os.path.join(ROOT, imgs[k]), base).replace(chr(92), '/')) + '>' if k in imgs else ''}</td>"
                        for k in ("port", "ref", "diff"))
        h.append(f"<tr><td><b>{html.escape(r['scene'])}</b><br>{html.escape(r['shot'])} vs {r['against']}<br>"
                 f"<small>{txt}</small></td><td><span class='v' style='background:{color.get(v, '#c33')}'>{v}</span>"
                 f"</td>{cells}</tr>")
    h.append("</table></body></html>")
    with open(os.path.join(path, "index.html"), "w", encoding="utf-8") as f:
        f.write("\n".join(h))
    return os.path.join(path, "index.html")


def tally(rows, runs):
    counts = {}
    for r in rows:
        counts[r["verdict"]] = counts.get(r["verdict"], 0) + 1
    bad_runs = [n for n, r in runs.items() if r["status"] != "PASS"]
    return counts, bad_runs


def print_rows(rows):
    for r in rows:
        if r["verdict"] in ("EXACT",):
            continue
        m = r.get("metrics")
        extra = (f"mad {m['mad']} over {m['over']} tile {m['tile']}" if m else "")
        if "state" in r:
            s = r["state"]
            extra = f"{s['common']} samples, {s['differ']} differ, {s['known']} known" + \
                    (f"; hashes {s['hash_differ']}" if s["hash_differ"] else "")
            if s["rows"]:
                f0 = s["rows"][0]
                extra += f"; first {f0['mark']} {f0['key']} {f0['fields']}"
        say(f"  {r['verdict']:6} {r['scene']}/{r['shot']} vs {r['against']}: {extra} {r.get('why') or ''}")


# ---------------------------------------------------------------------------------------------------- commands

def stamp(tag):
    return dt.datetime.now().strftime("%Y%m%d_%H%M%S") + (f"_{tag}" if tag else "")


def exe_path(a):
    p = a.exe if os.path.isabs(a.exe) else os.path.join(ROOT, a.exe)
    if not os.path.exists(p):
        p2 = os.path.join(PORT_DIR, a.exe)
        if os.path.exists(p2):
            return p2
        raise SystemExit(f"no executable {a.exe}")
    return p


def cmd_list(cfg, a):
    for s in cfg["scene"]:
        lines = expand_script(s["script"], cfg["macros"])
        shots = ", ".join(n for n, _ in script_shots(lines))
        x = "xemu" if s.get("xemu") else "-"
        say(f"{s['name']:18} {'/'.join(s['suite']):11} pads {s['pads']} {x:4} {s.get('desc', '')}\n"
            f"{'':18} shots: {shots}")


def cmd_run(cfg, a, record_baseline=False):
    exe = exe_path(a)
    scenes = pick_scenes(cfg, a)
    base = os.path.join(RUNS, stamp(a.tag or ("baseline" if record_baseline else "run")))
    say(f"porttest: {len(scenes)} scenes, {rel(exe)}, {a.gfx}, -> {rel(base)}")
    t0 = time.time()
    # --env K=V: test aids for a diagnostic run (agent 51: B3_RNGLOG=1, B3_STATELOG=6) or a negative control
    # (agent 50: B3_CRASHSEED=1); never for a baseline
    env = dict(kv.partition("=")[::2] for kv in a.env)
    if env and record_baseline:
        raise SystemExit("baseline: no --env (a reference is recorded with the scenes' own settings only)")
    results = run_many(cfg, scenes, base, exe, a.jobs, a.gfx, extra_env=env or None)
    rows = []
    if record_baseline:
        for r in results.values():
            if r["status"] == "PASS":
                save_baseline(r)
        say(f"baseline: {sum(r['status'] == 'PASS' for r in results.values())} scenes recorded under {rel(REFS_OWN)}/baseline")
    against = [] if record_baseline else (["baseline", "xemu"] if a.against == "both" else
                                          [] if a.against == "none" else [a.against])
    for ag in against:
        rows += compare_run(cfg, results, ag, REPORT)
    counts, bad = tally(rows, results)
    summary = {"stamp": os.path.basename(base), "exe": rel(exe), "scenes": len(scenes), "seconds": round(time.time() - t0),
               "against": against, "verdicts": counts, "runs_not_pass": bad,
               "runs": {n: {k: r[k] for k in ("status", "seconds", "frames", "script_fail", "crash", "dir")}
                        for n, r in results.items()}}
    print_rows(rows)
    if not a.no_report:
        p = write_report(summary, rows)
        say(f"report: {rel(p)}")
    say(f"runs: {len(results) - len(bad)}/{len(results)} PASS" + (f" (not: {', '.join(bad)})" if bad else "")
        + f"; verdicts: {counts}; {summary['seconds']} s")
    return 1 if bad or counts.get("FAIL") else 0


def cmd_rescore(cfg, a):
    """Compares a finished run directory again (after a change of masks, thresholds or KNOWN entries)."""
    if not a.dirs:
        raise SystemExit("rescore: give the run directory (build/porttest/runs/<stamp>_<tag>)")
    base = a.dirs[0]
    results = {}
    for p in sorted(glob.glob(os.path.join(base, "*", "result.json"))):
        with open(p, encoding="utf-8") as f:
            r = json.load(f)
        r["dir"] = os.path.dirname(p)
        r.update(parse_port_log(os.path.join(r["dir"], "err.log")))   # with the current parser
        if a.scene and not any(s in r["scene"] for s in a.scene):
            continue
        if any(s["name"] == r["scene"] for s in cfg["scene"]):
            results[r["scene"]] = r
    against = ["baseline", "xemu"] if a.against == "both" else [] if a.against == "none" else [a.against]
    rows = []
    for ag in against:
        rows += compare_run(cfg, results, ag, REPORT)
    counts, bad = tally(rows, results)
    print_rows(rows)
    summary = {"stamp": os.path.basename(base) + " (rescored)", "scenes": len(results), "against": against,
               "verdicts": counts, "runs_not_pass": bad,
               "runs": {n: {k: r.get(k) for k in ("status", "seconds", "frames", "script_fail", "crash", "dir")}
                        for n, r in results.items()}}
    p = write_report(summary, rows)
    say(f"rescore: {counts}; report {rel(p)}")
    return 1 if bad or counts.get("FAIL") else 0


def cmd_xemu(cfg, a):
    scenes = [s for s in pick_scenes(cfg, a) if s.get("xemu")]
    say(f"xemu references: {len(scenes)} scenes, ports {a.port}..{a.port + a.jobs - 1}")
    base = os.path.join(OUT, "xemu_runs", stamp(a.tag))
    ports = list(range(a.port, a.port + a.jobs))
    lock = threading.Lock()

    def one(s):
        with lock:
            port = ports.pop(0)
        try:
            say(f"  [xemu {port}] {s['name']} ...")
            r = xemu_capture(cfg, s, port, os.path.join(base, s["name"]))
            say(f"  [xemu {port}] {s['name']}: {r['status']} ({r.get('seconds')} s, shots {r.get('shots')})")
            return r
        finally:
            with lock:
                ports.append(port)
    with cf.ThreadPoolExecutor(max_workers=max(1, a.jobs)) as ex:
        results = list(ex.map(one, scenes))
    bad = [r["scene"] for r in results if r["status"] != "PASS"]
    say(f"xemu: {len(results) - len(bad)}/{len(results)} complete" + (f" (not: {', '.join(bad)})" if bad else ""))
    return 1 if bad else 0


def cmd_determinism(cfg, a):
    exe = exe_path(a)
    scenes = pick_scenes(cfg, a)
    base = os.path.join(RUNS, stamp(a.tag or "determinism"))
    env = dict(kv.partition("=")[::2] for kv in a.env)    # --env B3_RNGLOG=1 etc.: diagnostics for both runs
    r1 = run_many(cfg, scenes, os.path.join(base, "a"), exe, a.jobs, a.gfx, extra_env=env, label="run 1")
    r2 = run_many(cfg, scenes, os.path.join(base, "b"), exe, a.jobs, a.gfx, extra_env=env, label="run 2")
    rows = []
    th = thresholds(cfg, "determinism")
    for s in scenes:
        n = s["name"]
        x, y = r1[n], r2[n]
        if x["status"] != "PASS" or y["status"] != "PASS":
            rows.append({"scene": n, "shot": "(run)", "against": "run 2", "verdict": "FAIL",
                         "why": f"{x['status']} / {y['status']}"})
            continue
        if x["marks"] != y["marks"]:
            rows.append({"scene": n, "shot": "(marks)", "against": "run 2", "verdict": "FAIL",
                         "why": f"marks at other frames: {x['marks']} vs {y['marks']}"})
        for shot, _ in script_shots(expand_script(s["script"], cfg["macros"])):
            c = compare_shot(shot_files(x["dir"], shot), shot_files(y["dir"], shot), "port", s["masks"].get(shot, []),
                             th, os.path.join(REPORT, "img", "determinism", n), shot)
            if c["verdict"] == "FAIL" and shot in s["known"]:
                c["verdict"], c["why"] = "KNOWN", s["known"][shot]
            rows.append({"scene": n, "shot": shot, "against": "run 2", **c})
        sc = compare_states(x, y, cfg["known_state"])
        rows.append({"scene": n, "shot": "(state)", "against": "run 2", "verdict": state_verdict(sc), "state": sc})
    print_rows(rows)
    counts, bad = tally(rows, {**{k + "#1": v for k, v in r1.items()}, **{k + "#2": v for k, v in r2.items()}})
    p = write_report({"stamp": os.path.basename(base), "mode": "determinism", "verdicts": counts,
                      "runs": {**{k + " #1": v for k, v in r1.items()}, **{k + " #2": v for k, v in r2.items()}}}, rows)
    say(f"determinism: {counts}; report {rel(p)}")
    return 1 if counts.get("FAIL") else 0


def cmd_options(cfg, a):
    exe = exe_path(a)
    scenes = pick_scenes(cfg, a) if a.scene else [s for s in cfg["scene"] if "options" in s["suite"]]
    opts = cfg["options"]
    names = a.option or list(opts)
    base = a.dirs[0] if a.dirs else os.path.join(RUNS, stamp(a.tag or "options"))

    def runs(label, env):
        if a.dirs:      # re-score a finished options run: porttest.py options build/porttest/runs/<stamp>_options
            out = {}
            for s in scenes:
                p = os.path.join(base, label, s["name"], "result.json")
                if os.path.exists(p):
                    with open(p, encoding="utf-8") as f:
                        out[s["name"]] = json.load(f)
                else:
                    out[s["name"]] = {"status": "MISSING"}
            return out
        return run_many(cfg, scenes, os.path.join(base, label), exe, a.jobs, a.gfx, extra_env=env, label=label)
    say(f"options: {names} on {[s['name'] for s in scenes]}")
    ref = runs("off", None)
    rows = []
    for o in names:
        env = {k: v for k, v in opts[o]["env"].items()}
        on = runs(o, env)
        for s in scenes:
            n = s["name"]
            if ref[n]["status"] != "PASS" or on[n]["status"] != "PASS":
                rows.append({"scene": n, "shot": f"(state {o})", "against": "off", "verdict": "FAIL",
                             "why": f"runs {ref[n]['status']} / {on[n]['status']}"})
                continue
            known = cfg["known_state"] + [{"why": f"option {o}", **k} for k in opts[o].get("known_state", [])]
            sc = compare_states(ref[n], on[n], known, fields=opts[o].get("fields"),
                                kinds=opts[o].get("kinds", ["race"]), marks=s.get("option_marks"))
            if not opts[o].get("hashes", False):
                sc["hash_differ"] = []
            rows.append({"scene": n, "shot": f"(state {o})", "against": "off", "verdict": state_verdict(sc),
                         "state": sc})
    print_rows(rows)
    counts = {}
    for r in rows:
        counts[r["verdict"]] = counts.get(r["verdict"], 0) + 1
    p = write_report({"stamp": os.path.basename(base), "mode": "options", "verdicts": counts, "runs": {
        f"{n} off": r for n, r in ref.items()}}, rows)
    say(f"options: {counts}; report {rel(p)}")
    return 1 if counts.get("FAIL") else 0


def ffmpeg_exe():
    try:
        import imageio_ffmpeg
        return imageio_ffmpeg.get_ffmpeg_exe()
    except Exception:  # noqa: BLE001
        return shutil.which("ffmpeg")


def cmd_movies(cfg, a):
    """Shots of the port while it plays the boot movies full screen, each matched against FFmpeg's decode of the
    same .xmv in a window of frames around the expected time: the best MAD and the frame offset (a steady
    offset = the right frames in order; a jump = a skipped / repeated frame or a restarted movie)."""
    np, Image = _np()
    exe = exe_path(a)
    ff = ffmpeg_exe()
    if not ff:
        say("movies: no ffmpeg (pip install imageio-ffmpeg)")
        return 2
    mv = cfg["movies"]
    scene = {"name": "movies", "pads": 1, "hdd": "", "env": {}, "masks": {}, "known": {}, "suite": [],
             "script": mv["script"], "xmv_frames": 0, "frame_cap": mv.get("frame_cap", 4000)}
    base = os.path.join(RUNS, stamp(a.tag or "movies"))
    r = run_port(cfg, scene, os.path.join(base, "port"), exe, a.gfx, extra_env={"B3_EVENTS": "2",
                 "B3_SHOTEVERY": f"{mv.get('every', 7)}:1"})
    say(f"movies run: {r['status']} ({r['seconds']} s)")
    # the movie files opened, with their frame
    opens = [(f, e.split(" ", 1)[1]) for f, e in r["events"] if e.startswith("file ") and e.lower().endswith(".xmv")]
    shots = sorted((int(m.group(1)), p) for p in glob.glob(os.path.join(r["dir"], "shot_*.png"))
                   for m in [re.match(r"shot_(\d+)\.png$", os.path.basename(p))] if m)
    rows = []
    for k, (f0, name) in enumerate(opens):
        f1 = opens[k + 1][0] if k + 1 < len(opens) else 10 ** 9
        mine = [(f, p) for f, p in shots if f0 + 3 < f < f1 - 2]
        if a.movie and not any(x.lower() in name.lower() for x in a.movie):
            continue
        host = os.path.join(DISC, name.replace("D:\\", "").replace("d:\\", "").replace("\\", os.sep).lstrip("\\/"))
        if not os.path.exists(host) or not mine:
            rows.append({"movie": name, "verdict": "SKIP", "why": "file or shots missing"})
            continue
        stem = os.path.splitext(os.path.basename(host))[0]
        full = [m.lower() for m in mv.get("full_screen", [])]
        if full and stem.lower() not in full:
            rows.append({"movie": name, "verdict": "SKIP", "why": "not a full-screen movie (menu backdrop under the UI)"})
            say(f"  SKIP  {name}: not listed in movies.full_screen (a backdrop under the UI)")
            continue
        fdir = os.path.join(base, "ffmpeg", os.path.basename(host))
        os.makedirs(fdir, exist_ok=True)
        # resampled to a constant rate by the frames' own time stamps (the XMVs hold their first frame 0.5 s, then
        # run at 30 fps; the demuxer reports a 1 kHz time base), so frame j is at j / fps seconds
        fps = mv.get("fps", 60.0)
        subprocess.run([ff, "-v", "error", "-i", host, "-vf", f"fps={fps},scale=640:480",
                        os.path.join(fdir, "f_%05d.png")], timeout=180)
        frames = sorted(glob.glob(os.path.join(fdir, "f_*.png")))
        small = tuple(mv.get("compare_size", [160, 120]))   # the game draws the movie quad with its own scale:
        cache = {}                                          # compare small pictures (timing, not geometry)

        def frame_img(j):
            if j not in cache:
                cache[j] = load_img(frames[j], "port", small).astype(np.int16)
            return cache[j]
        res = []
        for f, p in mine:
            t = (f - f0) / 59.94
            c = int(t * fps)
            if c >= len(frames) - 3:     # at / after the movie's end (the last frame held, the fade to the next)
                continue
            P = load_img(p, "port", small).astype(np.int16)
            mads = [(float(np.abs(P - frame_img(j)).mean()), j - c)
                    for j in range(max(0, c - a.window), min(len(frames), c + a.window + 1))]
            if not mads:
                continue
            mads.sort()
            # still frames match several decoded frames equally: the offset is only meaningful when the near-ties
            # are neighbours (a 30 fps frame is two 60 Hz frames)
            ties = [o for m, o in mads if m <= mads[0][0] + mv.get("tie", 0.25)]
            res.append({"frame": f, "mad": round(mads[0][0], 2), "offset": mads[0][1],
                        "ambiguous": max(ties) - min(ties) > 2})
        th = mv.get("mad", 6.0)
        offs = [x["offset"] for x in res if not x["ambiguous"]]
        jumps = sum(1 for i in range(1, len(offs)) if abs(offs[i] - offs[i - 1]) > mv.get("jump", 3))
        edge = sum(1 for o in offs if abs(o) >= a.window)
        worst = max((x["mad"] for x in res), default=0)
        dark = all(load_img(p, "port").mean() < 4 for _, p in mine)
        v = "SKIP" if dark else ("FAIL" if worst > th or jumps or edge else "CLOSE")
        rows.append({"movie": name, "verdict": v, "shots": len(res), "worst_mad": worst,
                     "median_mad": sorted(x["mad"] for x in res)[len(res) // 2] if res else None,
                     "offsets": offs, "jumps": jumps, "at_window_edge": edge, "decoded": len(frames)})
        say(f"  {v:5} {name}: {len(res)} shots ({len(frames)} decoded frames), MAD median {rows[-1]['median_mad']} "
            f"worst {worst}, {jumps} jumps, {edge} at the window edge, offsets {offs}")
    with open(os.path.join(base, "movies.json"), "w", encoding="utf-8") as f:
        json.dump(rows, f, indent=1)
    return 1 if any(x["verdict"] == "FAIL" for x in rows) else 0


def pct(v, q):
    if not v:
        return 0.0
    s = sorted(v)
    return s[min(len(s) - 1, int(q * (len(s) - 1) + 0.5))]


def frametrace_hitches(trace, ft_rows, marks, over_ms):
    """Presents over `over_ms` in a $B3_FRAMETRACE csv (gfx.h "frame trace"), with the script mark they fall in
    (the present -> frame map from the $B3_FRAMETIME rows) and their renderer parts."""
    if not os.path.exists(trace):
        return []
    frame_of = {x[0] - 1: x[1] for x in ft_rows}      # FRAMETIME counts presents from 1, the trace from 0
    out = []
    with open(trace, encoding="utf-8") as f:
        head = next(f).strip().split(",")
        for line in f:
            p = line.strip().split(",")
            if len(p) != len(head):
                continue
            row = dict(zip(head, p))
            ms = float(row["dt_ms"])
            if ms <= over_ms:
                continue
            pr = int(row["present"])
            fr = frame_of.get(pr, -1)
            mark = "start"
            for m, mf in marks:
                if mf <= fr:
                    mark = m
            parts = []
            for k in ("shader_compile", "shader_load", "pipeline", "tex_create", "tex_upload", "tex_hash", "present"):
                if float(row.get(k + "_ms", 0)) >= 0.5:
                    parts.append(f"{k} {float(row[k + '_ms']):.1f} ({row[k + '_n']})")
            parts.append(f"other {float(row['other_ms']):.1f}")
            out.append({"present": pr, "frame": fr, "mark": mark, "ms": ms, "parts": ", ".join(parts)})
    return out


def cmd_timing(cfg, a):
    exe = exe_path(a)
    name = a.scene[0] if a.scene else cfg["settings"].get("timing_scene", "race_hud")
    scene = next(s for s in cfg["scene"] if s["name"] == name)
    base = os.path.join(RUNS, stamp(a.tag or "timing"))
    csv = os.path.join(base, "frametime.csv")
    trace = os.path.join(base, "frametrace.csv")
    os.makedirs(base, exist_ok=True)
    env = {"B3_FRAMETIME": csv, "B3_FRAMETRACE": trace}
    if a.real:
        env.update({"B3_FPS": a.fps})
    if a.refresh:
        env["B3_REFRESH"] = a.refresh
    for kv in a.env:
        k, _, v = kv.partition("=")
        env[k] = v
    r = run_port(cfg, scene, os.path.join(base, name), exe, a.gfx, extra_env=env, real_clock=a.real)
    say(f"timing run: {r['status']} ({r['seconds']} s)")
    rows = []
    with open(csv, encoding="utf-8") as f:
        next(f)
        for line in f:
            p = line.strip().split(",")
            if len(p) >= 6:   # present, frame, steps, extra, t_ms, dt_ms[, blanks]
                rows.append((int(p[0]), int(p[1]), int(p[2]), int(p[3]), float(p[4]), float(p[5]),
                             int(p[6]) if len(p) > 6 else 1))
    # the window to measure: from the mark named by --from (default: the scene's timing_from), to the end
    marks = dict((m, f) for m, f in r["marks"])
    start = marks.get(a.from_mark or scene.get("timing_from", ""), 0)
    w = [x for x in rows if x[1] >= start]
    if len(w) < 10:
        say("timing: too few presents")
        return 2
    dts = [x[5] for x in w[1:]]
    secs = (w[-1][4] - w[0][4]) / 1000.0
    steps = w[-1][2] - w[0][2]
    sims = sum(1 for x in w if not x[3])
    out = {"presents": len(w), "seconds": round(secs, 2), "presents_per_s": round(len(w) / secs, 1),
           "sim_frames_per_s": round(sims / secs, 1), "steps_per_s": round(steps / secs, 1),
           "p50_ms": round(pct(dts, 0.5), 2), "p95_ms": round(pct(dts, 0.95), 2), "p99_ms": round(pct(dts, 0.99), 2),
           "max_ms": round(max(dts), 2), "over_20ms": round(sum(d > 20 for d in dts) / len(dts), 4),
           # the game's 30 Hz mode (crash cameras, replays, results, split screen) asks for two blanks per Swap:
           # a present is late when it took more than its own period + 4 ms
           "blanks2_share": round(sum(x[6] >= 2 for x in w[1:]) / len(dts), 4),
           "late_share": round(sum(x[5] > x[6] * 1000 / 59.94 + 4 for x in w[1:] if not x[3]) / len(dts), 4),
           "clock": "real" if a.real else "virtual (unpaced: measures how fast the host runs the game)"}
    out["hitches"] = frametrace_hitches(trace, rows, r["marks"], a.hitch_ms)
    say(json.dumps({k: v for k, v in out.items() if k != "hitches"}, indent=1))
    h = out["hitches"]
    say(f"hitches over {a.hitch_ms} ms in the whole run (B3_FRAMETRACE, fresh cache): {len(h)}, "
        f"{sum(x['ms'] for x in h):.0f} ms in total")
    for x in h:
        say(f"  present {x['present']} frame {x['frame']} ({x['mark']}): {x['ms']:.1f} ms: {x['parts']}")
    with open(os.path.join(base, "timing.json"), "w", encoding="utf-8") as f:
        json.dump(out, f, indent=1)
    return 0


def display_refresh_hz():
    """The primary display's refresh rate (Windows EnumDisplaySettingsW, ENUM_CURRENT_SETTINGS), 0 if unknown."""
    try:
        import ctypes
        from ctypes import wintypes

        class DEVMODEW(ctypes.Structure):
            _fields_ = [("name", ctypes.c_wchar * 32), ("ver", wintypes.WORD * 2), ("size", wintypes.WORD),
                        ("extra", wintypes.WORD), ("fields", wintypes.DWORD), ("u", ctypes.c_byte * 16),
                        ("c", ctypes.c_short * 5), ("form", ctypes.c_wchar * 32), ("lp", wintypes.WORD),
                        ("bpp", wintypes.DWORD), ("w", wintypes.DWORD), ("h", wintypes.DWORD),
                        ("flags", wintypes.DWORD), ("hz", wintypes.DWORD)]
        d = DEVMODEW()
        d.size = ctypes.sizeof(DEVMODEW)
        if ctypes.windll.user32.EnumDisplaySettingsW(None, -1, ctypes.byref(d)):
            return int(d.hz)
    except Exception:
        pass
    return 0


RX_INTERP = re.compile(r"deburn3: interp frame (\d+) present (\d+) (extra|game \(not presented\)|game) alpha ([\d.]+)")


def pacing_analyse(err_log, csv, rate, start, end, fps=59.94, tol=0.25):
    """The FRAME RATE extra frames' alphas between the frames `start` and `end` (B3_INTERPLOG lines) against the rate
    grid: consecutive presents must be 1 / rate apart in present time, i.e. their alphas (t - period start) / period
    must step by (1 / rate) / (blanks / fps), across period boundaries too (alpha + 1); interp.cpp SimPeriod: a period
    is the Swap's vertical blanks (2 in the game's 30 Hz mode), whatever the steps. A step outside expected +- tol x
    expected FAILs ("uneven"), as does a near-repeat (a step under tol x expected: the same picture twice)."""
    blanks = {}
    pres_t = []
    with open(csv, encoding="utf-8") as f:
        next(f)
        for line in f:
            p = line.strip().split(",")
            if len(p) >= 6:
                fr = int(p[1])
                blanks.setdefault(fr, int(p[6]) if len(p) > 6 else 1)
                if start <= fr < end:
                    pres_t.append(float(p[4]))
    ex = []          # (frame, present, alpha) of the presented extra frames
    fallback = 0     # game frames presented because no extra fitted (a host too slow for the rate)
    with open(err_log, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = RX_INTERP.search(line)
            if not m:
                continue
            fr = int(m.group(1))
            if not start <= fr < end:
                continue
            if m.group(3) == "extra":
                ex.append((fr, int(m.group(2)), float(m.group(4))))
            elif m.group(3) == "game":
                fallback += 1
    good, uneven, repeat, skipped = 0, 0, 0, 0
    worst = []
    for (f1, p1, a1), (f2, p2, a2) in zip(ex, ex[1:]):
        if p2 != p1 + 1:
            skipped += 1               # a present between them that is not an extra (a fallback / a menu frame)
            continue
        s1, s2 = blanks.get(f1, 0), blanks.get(f2, 0)
        if f2 == f1:
            d = a2 - a1
        elif f2 == f1 + 1 and s1 == s2:
            d = a2 + 1.0 - a1
        else:
            skipped += 1               # a new schedule (paused / late) or a period of another length
            continue
        if s2 <= 0:
            skipped += 1
            continue
        want = fps / rate / s2
        if abs(d - want) <= tol * want:
            good += 1
        else:
            if d < tol * want:
                repeat += 1
            else:
                uneven += 1
            if len(worst) < 8:
                worst.append(f"frame {f1}->{f2} present {p1}->{p2}: alpha {a1:.4f} -> {a2:.4f} (step {d:.4f}, "
                             f"expected {want:.4f})")
    n = good + uneven + repeat
    secs = (pres_t[-1] - pres_t[0]) / 1000.0 if len(pres_t) > 1 else 0.0
    out = {"rate": rate, "frames": [start, end], "extras": len(ex), "pairs": n, "good": good, "uneven": uneven,
           "repeat": repeat, "skipped": skipped, "fallback_presents": fallback,
           "good_share": round(good / n, 4) if n else 0.0,
           "presents_per_s": round(len(pres_t) / secs, 1) if secs else 0.0,
           "alphas_sample": [round(x[2], 4) for x in ex[len(ex) // 2: len(ex) // 2 + 9]], "worst": worst}
    out["verdict"] = "PASS" if n >= 100 and good / n >= 0.95 and repeat <= 0.01 * n else "FAIL"
    if n < 100:
        out["why"] = f"too few extra-frame pairs ({n}): FRAME RATE did not run?"
    elif out["verdict"] == "FAIL":
        out["why"] = f"{uneven} uneven + {repeat} repeated alpha steps of {n}"
    if out["presents_per_s"] and out["presents_per_s"] < 0.9 * rate:
        out["warn"] = f"presents {out['presents_per_s']} / s, under 90 % of {rate} (a host too slow, or the window hidden)"
    return out


def cmd_pacing(cfg, a):
    """Real-clock FRAME RATE pacing with VSync: the extra frames' alphas must sit on the rate's grid (port-testing.md
    "Pacing check"). The virtual-clock suite cannot see this class of bug (its present clock is the present count)."""
    if a.dirs:   # re-analyse a finished pacing run: build/porttest/runs/<stamp>_pacing
        bad = 0
        for d in sorted(glob.glob(os.path.join(a.dirs[0], "*hz*"))):
            if not os.path.isdir(d):
                continue
            tag = os.path.basename(d)
            r = parse_port_log(os.path.join(d, "err.log"))
            marks = dict((m, f) for m, f in r["marks"])
            if "pacing" not in marks:
                continue
            res = pacing_analyse(os.path.join(d, "err.log"), os.path.join(a.dirs[0], f"{tag}.frametime.csv"),
                                 float(tag.split("hz")[0]), marks["pacing"], marks.get("pacing_end", 1 << 31),
                                 fps=float(a.fps))
            ok = (res["verdict"] == "FAIL") if tag.endswith("_old") else (res["verdict"] == "PASS")
            bad += not ok
            say(f"  {'PASS' if ok else 'FAIL':5} {tag}: {res['good']}/{res['pairs']} on the grid, {res['uneven']} uneven, "
                f"{res['repeat']} repeated" + (" (the old timing: must FAIL)" if tag.endswith("_old") else ""))
            for w in res["worst"][:4]:
                say(f"        {w}")
        return 1 if bad else 0
    exe = exe_path(a)
    scene = next(s for s in cfg["scene"] if s["name"] == (a.scene[0] if a.scene else "pacing"))
    disp = display_refresh_hz()
    if a.rates:
        rates = [float(x) for x in a.rates.split(",")]
    else:
        if disp <= 61:
            say(f"pacing: display refresh {disp} Hz: nothing to interpolate (give --rates)")
            return 2
        below = 120 if disp > 130 else disp / 2
        rates = [float(disp)] + ([float(below)] if below > 61 else [])
    base = os.path.join(RUNS, stamp(a.tag or "pacing"))
    os.makedirs(base, exist_ok=True)
    runs = [(r, False) for r in rates] + ([(rates[0], True)] if a.selftest else [])
    say(f"pacing: display {disp} Hz, rates {rates}{', + the old VSync timing (selftest)' if a.selftest else ''}, "
        f"{rel(exe)} -> {rel(base)}")
    results = []
    for rate, old in runs:
        tag = f"{int(rate)}hz" + ("_old" if old else "")
        csv = os.path.join(base, f"{tag}.frametime.csv")
        env = {"B3_FRAMETIME": csv, "B3_FPS": a.fps, "B3_REFRESH": f"{rate:g}", "B3_VSYNC": "1",
               "B3_INTERPLOG": "1-4000000000"}
        if old:
            env["B3_INTERPVSYNCNOW"] = "1"
        for kv in a.env:
            k, _, v = kv.partition("=")
            env[k] = v
        r = run_port(cfg, scene, os.path.join(base, tag), exe, a.gfx, extra_env=env, real_clock=True)
        marks = dict((m, f) for m, f in r["marks"])
        if r["status"] != "PASS" or "pacing" not in marks or not os.path.exists(csv):
            say(f"  {tag}: run {r['status']} {r.get('script_fail') or ''} (marks {list(marks)})")
            results.append({"run": tag, "verdict": "ERROR", "status": r["status"]})
            continue
        res = pacing_analyse(os.path.join(r["dir"], "err.log"), csv, rate, marks["pacing"],
                             marks.get("pacing_end", 1 << 31), fps=float(a.fps))
        res["run"] = tag
        if old:   # the negative control: the old timing must be caught
            res["selftest"] = "PASS (the old timing FAILs)" if res["verdict"] == "FAIL" else "FAIL (not caught)"
            res["verdict"] = "PASS" if res["verdict"] == "FAIL" else "FAIL"
        results.append(res)
        say(f"  {res['verdict']:5} {tag}: {res['good']}/{res['pairs']} alpha steps on the grid, {res['uneven']} uneven, "
            f"{res['repeat']} repeated, {res['fallback_presents']} fallback presents, {res['presents_per_s']} presents/s; "
            f"alphas {res['alphas_sample']}" + (f"; {res['why']}" if res.get("why") else "")
            + (f"; WARN {res['warn']}" if res.get("warn") else "") + (f"; selftest {res['selftest']}" if old else ""))
        for w in res["worst"][:4]:
            say(f"        {w}")
    with open(os.path.join(base, "pacing.json"), "w", encoding="utf-8") as f:
        json.dump({"display_hz": disp, "results": results}, f, indent=1)
    bad = [x for x in results if x["verdict"] != "PASS"]
    say(f"pacing: {len(results) - len(bad)}/{len(results)} PASS ({rel(base)})")
    return 1 if bad else 0


def cmd_compare(cfg, a):
    x, y = parse_port_log(os.path.join(a.dirs[0], "err.log")), parse_port_log(os.path.join(a.dirs[1], "err.log"))
    sc = compare_states(x, y, cfg["known_state"])
    say(json.dumps({k: sc[k] for k in ("common", "differ", "known", "only_a", "only_b", "hash_differ")}))
    for r in sc["rows"]:
        say(f"  {r}")
    th = thresholds(cfg, "baseline")
    names = sorted({re.sub(r"^shot_|(\.\d+)?\.png$", "", os.path.basename(p))
                    for p in glob.glob(os.path.join(a.dirs[0], "shot_*.png"))})
    for n in names:
        c = compare_shot(shot_files(a.dirs[0], n), shot_files(a.dirs[1], n), "port", [], th,
                         os.path.join(OUT, "compare"), n)
        say(f"  {c['verdict']:6} {n} {c.get('metrics')}")
    return 0


def read_ini(path):
    """{(section, key): value} of an ini file (comments dropped)."""
    out, sec = {}, ""
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if not line or line[0] in ";#":
                continue
            if line.startswith("["):
                sec = line.strip("[]").lower()
                continue
            if "=" in line:
                k, v = line.split("=", 1)
                out[(sec, k.strip().lower())] = v.strip()
    return out


def write_ini(path, d):
    secs = {}
    for (s, k), v in d.items():
        secs.setdefault(s, []).append((k, v))
    with open(path, "w", encoding="utf-8") as f:
        f.write("; porttest units: mutated settings\n")
        for s, kv in secs.items():
            f.write(f"\n[{s}]\n" + "".join(f"{k}={v}\n" for k, v in kv))


def cmd_units(cfg, a):
    """Port pieces without a picture (headless): the settings file round trip, the b3port.ini migration, the key map
    kept through a save, and the mixer's category routing (the GAME / MUSIC / ANNOUNCER dials)."""
    exe = exe_path(a)
    u = cfg["units"]
    base = os.path.join(RUNS, stamp(a.tag or "units"))
    os.makedirs(base, exist_ok=True)
    results = []

    def scene(name, script, env=None, hdd=""):
        return {"name": name, "pads": 1, "hdd": hdd, "env": env or {}, "masks": {}, "known": {}, "suite": [], "classic_menu": 0,
                "script": script}

    def run(name, script, extra_env, frame_cap=True):
        s = scene(name, script)
        if not frame_cap:
            extra_env = {**extra_env, "B3_FRAMES": None}
        return run_port(cfg, s, os.path.join(base, name), exe, "headless", extra_env=extra_env)

    def ok(name, cond, detail):
        results.append({"test": name, "verdict": "PASS" if cond else "FAIL", "detail": detail})
        say(f"  {'PASS' if cond else 'FAIL'} {name}: {detail}")

    # 1. defaults written by a Confirm on PC SETTINGS > GRAPHICS (anti-aliasing one step right)
    ini1 = os.path.join(base, "s1.ini")
    r = run("settings_write", u["confirm_script"], {"B3_INI": ini1})
    ok("settings: a Confirm writes the file", r["status"] == "PASS" and os.path.exists(ini1),
       f"run {r['status']}, file {'there' if os.path.exists(ini1) else 'missing'}")
    if not os.path.exists(ini1):
        return 1
    d1 = read_ini(ini1)
    aa = d1.get(("graphics", "anti_aliasing"))
    ok("settings: the change is in the file", aa == "1", f"anti_aliasing={aa}")
    # 2. round trip: every other value mutated, the same Confirm again: everything kept, the change applied again
    d2 = dict(d1)
    for key, v in u["mutate"].items():
        s, k = key.split(".", 1)
        d2[(s, k)] = str(v)
    d2[("graphics", "anti_aliasing")] = "0"
    ini2 = os.path.join(base, "s2.ini")
    write_ini(ini2, d2)
    r = run("settings_roundtrip", u["confirm_script"], {"B3_INI": ini2})
    d3 = read_ini(ini2)
    want = dict(d2)
    want[("graphics", "anti_aliasing")] = "1"
    diff = {f"{s}.{k}": (want.get((s, k)), d3.get((s, k))) for (s, k) in set(want) | set(d3)
            if want.get((s, k)) != d3.get((s, k))}
    ok("settings: round trip keeps every value (keys included)", r["status"] == "PASS" and not diff,
       f"run {r['status']}; differences {diff}" if diff else f"{len(d3)} values kept")
    # 3. migration: only b3port.ini in the working directory, no $B3_INI, not a scripted run (no frame cap)
    mdir = os.path.join(base, "migrate")
    old = os.path.join(base, "b3port.ini")
    write_ini(old, d2)
    s = scene("settings_migrate", u["confirm_script"])
    r = run_port(cfg, s, mdir, exe, "headless", extra_env={"B3_INI": None, "B3_FRAMES": None},
                 files={"b3port.ini": old})
    newp = os.path.join(mdir, "deburn3.ini")
    log = open(os.path.join(mdir, "err.log"), encoding="utf-8", errors="replace").read()
    d4 = read_ini(newp) if os.path.exists(newp) else {}
    diff = {f"{s_}.{k}": (want.get((s_, k)), d4.get((s_, k))) for (s_, k) in set(want) | set(d4)
            if want.get((s_, k)) != d4.get((s_, k))}
    told = re.search(r"reading the old \S*b3port\.ini", log) is not None
    ok("settings: b3port.ini migrates to deburn3.ini", r["status"] == "PASS" and told
       and os.path.exists(newp) and not diff and os.path.exists(os.path.join(mdir, "b3port.ini")),
       f"run {r['status']}, migrate line {'yes' if told else 'no'}, "
       f"deburn3.ini {'written' if os.path.exists(newp) else 'missing'}, differences {diff}")
    # 4. mixer category routing: each dial at 0 silences its category only (B3_AUDIO_STATS audio-cats lines)
    rx = re.compile(r"audio-cats: game (\S+)/\S+ \(dial \d+%\) music (\S+)/\S+ \(dial \d+%\) speech (\S+)/\S+")

    def cats(name, env):
        rr = run(name, u["audio_script"], {"B3_AUDIO_STATS": "1", **env})
        vals = {"game": [], "music": [], "speech": []}
        for line in open(os.path.join(rr["dir"], "err.log"), encoding="utf-8", errors="replace"):
            m = rx.search(line)
            if m:
                for k, v in zip(("game", "music", "speech"), m.groups()):
                    vals[k].append(float(v))
        return rr, {k: max(v) if v else None for k, v in vals.items()}
    r0, c0 = cats("mix_default", {})
    ok("mixer: game and music both sound by default", r0["status"] == "PASS" and (c0["game"] or -999) > -120
       and (c0["music"] or -999) > -120, f"loudest second per category (dB rms) {c0}")
    for dial, cat in (("B3_AUDIO_MUSIC", "music"), ("B3_AUDIO_GAME", "game")):
        rr, c = cats(f"mix_{cat}0", {dial: "0"})
        other = "game" if cat == "music" else "music"
        ok(f"mixer: {dial}=0 silences {cat} only", rr["status"] == "PASS" and (c[cat] is not None and c[cat] <= -179)
           and (c[other] or -999) > -120, f"{c}")
    bad = [x for x in results if x["verdict"] != "PASS"]
    with open(os.path.join(base, "units.json"), "w", encoding="utf-8") as f:
        json.dump(results, f, indent=1)
    say(f"units: {len(results) - len(bad)}/{len(results)} PASS ({rel(base)})")
    return 1 if bad else 0


def cmd_init(cfg, a):
    """Copies the saved HDDs the scenes use into build/porttest/hdd/ (outside git)."""
    for dst, src in cfg["settings"].get("hdd_sources", {}).items():
        d = os.path.join(ROOT, dst)
        s = os.path.join(ROOT, src)
        if os.path.exists(d):
            say(f"{dst}: exists")
            continue
        if not os.path.isdir(s):
            say(f"{dst}: source {src} missing")
            continue
        shutil.copytree(s, d)
        say(f"{dst}: copied from {src}")
    return 0


UNLOCK_PORT_HDD = "build/porttest/hdd/unlocked"            # the port's unlocked profile (a B3_HDD folder)
UNLOCK_XEMU_HDD = "build/porttest/hdd/unlocked_xemu.qcow2"  # the original's (an xemu HDD image)
PROFILE_OFF = 0xE374                                        # SSaveSlot::profile (include/game/savegame.h)


def check_unlocked_slot(data):
    """The unlock_pokes values in a save slot's profile record: event levels (+0x386), garage (+0x451), points."""
    if len(data) < 0xEA00 or struct.unpack_from("<i", data, 0)[0] != 0x10:
        return "not a version-0x10 save slot"
    lv = data[PROFILE_OFF + 0x386:PROFILE_OFF + 0x386 + 73]
    cars = data[PROFILE_OFF + 0x451:PROFILE_OFF + 0x451 + 67]
    pts = struct.unpack_from("<i", data, PROFILE_OFF + 0x40)[0]
    if list(lv[:70]) != [3] * 70 or any(c != 1 for c in cars) or pts < 20000000:
        return f"profile not unlocked (levels {list(lv[:8])}.., cars {sum(cars)}/67, points {pts})"
    return None


def cmd_unlock(cfg, a):
    """The unlocked profile (port-testing.md "Unlocks and forced results"): the unlock_gen scene on the port (the
    game's own save code writes it), copied to UNLOCK_PORT_HDD; with --against xemu|both also on the original in
    xemu (--keep-hdd), kept as UNLOCK_XEMU_HDD. Generated files stay under build/ (never in git)."""
    scene = next(s for s in cfg["scene"] if s["name"] == "unlock_gen")
    rc = 0
    if a.against in ("baseline", "both", "none"):
        exe = exe_path(a)
        rundir = os.path.join(RUNS, stamp(a.tag or "unlock"), "unlock_gen")
        r = run_port(cfg, scene, rundir, exe, a.gfx)
        saves = [os.path.join(dp, f) for dp, _, fs in os.walk(os.path.join(rundir, "hdd")) for f in fs
                 if f.startswith("Profile")]
        why = r["status"] if r["status"] != "PASS" else (
            "no save written" if not saves else check_unlocked_slot(open(saves[0], "rb").read()))
        if why:
            say(f"unlock (port): FAIL: {why} ({rel(rundir)})")
            rc = 1
        else:
            dst = os.path.join(ROOT, UNLOCK_PORT_HDD)
            if os.path.exists(dst):
                shutil.rmtree(dst)
            shutil.copytree(os.path.join(rundir, "hdd"), dst)
            say(f"unlock (port): {rel(saves[0])} -> {UNLOCK_PORT_HDD} ({r['seconds']} s)")
    if a.against in ("xemu", "both"):
        dst = os.path.join(ROOT, UNLOCK_XEMU_HDD)
        tmp = dst + ".new"
        if os.path.exists(tmp):
            os.remove(tmp)
        r = xemu_capture(cfg, scene, a.port, os.path.join(OUT, "xemu_runs", stamp(a.tag or "unlock"), "unlock_gen"),
                         keep_hdd=tmp)
        log = open(os.path.join(ROOT, r["log"]), encoding="utf-8", errors="replace").read() if r.get("log") else ""
        done = "macro step 15/15" in log
        if not done or not os.path.exists(tmp):
            say(f"unlock (xemu): FAIL: {r['status']}, the macro did not reach the autosave ({r.get('log')})")
            rc = 1
        else:
            os.replace(tmp, dst)
            say(f"unlock (xemu): {UNLOCK_XEMU_HDD} ({r['seconds']} s; load it with the scenes to check it)")
    return rc


SAVE_POINTS_OFF = 0xE374 + 0x40     # SSaveSlot.profile (+0xE374) . Burnout points (+0x40): the byte save_corrupt flips


def slot_files(hdd):
    return sorted(os.path.join(dp, f) for dp, _, fs in os.walk(hdd) for f in fs if f.startswith("Profile"))


def cmd_saves(cfg, a):
    """Save safety (port only; port-testing.md "Save safety"): save_write changes the unlocked profile (a won race)
    and quits after the autosave; save_reload loads that HDD: the profile state must hash as it did when saved, and
    the load must not rewrite the file. save_corrupt / save_truncated load a damaged copy of the slot (one byte of
    the record flipped / the file cut to 4 KB): the run must end its script (the refusal acknowledged, the main menu
    reached through NEW PROFILE's path), no crash. Exit 1 on any failed check."""
    exe = exe_path(a)
    scenes = {s["name"]: s for s in cfg["scene"]}
    base = os.path.join(RUNS, stamp(a.tag or "saves"))
    os.makedirs(base, exist_ok=True)
    checks = []

    def ok(name, cond, detail):
        checks.append((name, bool(cond), detail))
        say(f"  {'PASS' if cond else 'FAIL'}  {name}: {detail}")

    def run(name, hdd=None):
        s = dict(scenes[name])
        if hdd is not None:
            s["hdd"] = hdd
        r = run_port(cfg, s, os.path.join(base, name), exe, a.gfx)
        say(f"  [port] {name}: {r['status']} ({r['seconds']} s, {r['frames']} frames)" +
            (f" {r['script_fail'] or r['crash'] or ''}" if r["status"] != "PASS" else ""))
        return r

    say(f"porttest saves: {rel(exe)} -> {rel(base)}")
    src_slots = slot_files(hdd_source(scenes["save_write"]["hdd"]))
    w = run("save_write")
    ok("save_write runs", w["status"] == "PASS", w["status"])
    if w["status"] != "PASS":
        return 1
    whdd = os.path.join(w["dir"], "hdd")
    wslots = slot_files(whdd)
    before, saved = w["hashes"].get("unlock:before") or w["hashes"].get("mainmenu:before"), w["hashes"].get("saved:profile")
    ok("the race changed the profile", before and saved and before != saved, f"hash {before} -> {saved}")
    ok("the autosave rewrote the slot file", len(wslots) == 1 and len(src_slots) == 1 and
       open(wslots[0], "rb").read() != open(src_slots[0], "rb").read(), rel(wslots[0]) if wslots else "no slot file")
    wbytes = open(wslots[0], "rb").read() if wslots else b""
    ok("the slot file is whole", len(wbytes) == 0xEA00 and wbytes[:4] == b"\x10\0\0\0",
       f"{len(wbytes)} bytes, version {wbytes[:4].hex()}")

    r = run("save_reload", whdd)
    loaded = r["hashes"].get("loaded:profile")
    ok("save_reload runs", r["status"] == "PASS", r["status"])
    ok("reloaded = saved", loaded == saved, f"saved {saved}, reloaded {loaded}")
    rslots = slot_files(os.path.join(r["dir"], "hdd"))
    ok("the load left the file alone", rslots and open(rslots[0], "rb").read() == wbytes, "byte-equal" if rslots and
       open(rslots[0], "rb").read() == wbytes else "differs")

    for name, damage in (("save_corrupt", "flip"), ("save_truncated", "truncate")):
        if name not in scenes:
            continue
        chdd = os.path.join(base, f"{name}_hdd")
        if os.path.exists(chdd):
            shutil.rmtree(chdd)
        shutil.copytree(whdd, chdd)
        f = slot_files(chdd)[0]
        data = bytearray(open(f, "rb").read())
        if damage == "flip":
            data[SAVE_POINTS_OFF] ^= 0x01
        else:
            data = data[:0x1000]
        with open(f, "wb") as fh:     # test data under build/ (the damaged copy)
            fh.write(bytes(data))
        c = run(name, chdd)
        ok(f"{name} runs (refused, no crash)", c["status"] == "PASS", c["status"] + (f": {c['crash']}" if c["crash"] else ""))
        h = c["hashes"].get("menu:profile")
        ok(f"{name}: the damaged profile was not loaded", h is not None and h != saved, f"live {h}, saved {saved}")
    bad = [n for n, good, _ in checks if not good]
    say(f"saves: {len(checks) - len(bad)}/{len(checks)} checks PASS" + (f" (FAIL: {', '.join(bad)})" if bad else ""))
    with open(os.path.join(base, "saves.json"), "w", encoding="utf-8") as fh:
        json.dump([{"check": n, "pass": g, "detail": d} for n, g, d in checks], fh, indent=1)
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("command", choices=["list", "run", "baseline", "check", "xemu", "determinism", "options",
                                        "movies", "timing", "compare", "init", "units", "rescore", "unlock",
                                        "pacing", "saves"])
    ap.add_argument("dirs", nargs="*")
    ap.add_argument("--quick", action="store_true")
    ap.add_argument("--full", action="store_true")
    ap.add_argument("--scene", action="append")
    ap.add_argument("--against", default="baseline", choices=["baseline", "xemu", "both", "none"])
    ap.add_argument("--exe", default=os.environ.get("B3_PORTTEST_EXE", DEFAULT_EXE))
    ap.add_argument("--jobs", type=int, default=3)
    ap.add_argument("--gfx", default="vulkan", choices=["vulkan", "d3d11", "headless"])
    ap.add_argument("--tag", default="")
    ap.add_argument("--show", action="store_true", help="visible windows (default: hidden, except pacing / timing --real)")
    ap.add_argument("--no-report", action="store_true")
    ap.add_argument("--port", type=int, default=1341, help="first xemu GDB port (never 1250: the user's)")
    ap.add_argument("--option", action="append")
    ap.add_argument("--movie", action="append")
    ap.add_argument("--window", type=int, default=10,
                    help="movies: decoded 60 Hz frames either side of the expected one")
    ap.add_argument("--real", action="store_true", help="timing: the real clock, paced (see port-testing.md)")
    ap.add_argument("--fps", default="59.94")
    ap.add_argument("--refresh", default="", help="timing: B3_REFRESH (FRAME RATE)")
    ap.add_argument("--from", dest="from_mark", default="")
    ap.add_argument("--env", action="append", default=[],
                    help="timing / determinism / run: an extra B3_* variable for the runs, NAME=VALUE "
                         "(e.g. B3_INTERPLOG=1000-1040, B3_RNGLOG=1, B3_CRASHSEED=1 as a negative control)")
    ap.add_argument("--hitch-ms", type=float, default=25.0, help="timing: list presents longer than this")
    ap.add_argument("--no-seed", action="store_true",
                    help="runs neither read nor grow the cache seed next to the exe (a cold first launch)")
    ap.add_argument("--rates", default="", help="pacing: FRAME RATEs to test (default: the display's, and 120 or half)")
    ap.add_argument("--selftest", action="store_true",
                    help="pacing: also run the old VSync timing (B3_INTERPVSYNCNOW=1), which must be caught")
    ap.add_argument("--config", default=CONFIG)
    a = ap.parse_args()
    if a.port == 1250:
        raise SystemExit("port 1250 is the user's own xemu")
    cfg = load_config(a.config)
    SEED["on"] = not a.no_seed
    SHOW["on"] = a.show or a.command == "pacing" or (a.command == "timing" and a.real)
    if a.command == "list":
        return cmd_list(cfg, a)
    if a.command == "init":
        return cmd_init(cfg, a)
    if a.command == "run":
        return cmd_run(cfg, a)
    if a.command == "check":
        a.against = "baseline"
        return cmd_run(cfg, a)
    if a.command == "baseline":
        return cmd_run(cfg, a, record_baseline=True)
    if a.command == "xemu":
        return cmd_xemu(cfg, a)
    if a.command == "determinism":
        return cmd_determinism(cfg, a)
    if a.command == "options":
        return cmd_options(cfg, a)
    if a.command == "movies":
        return cmd_movies(cfg, a)
    if a.command == "timing":
        return cmd_timing(cfg, a)
    if a.command == "compare":
        return cmd_compare(cfg, a)
    if a.command == "pacing":
        return cmd_pacing(cfg, a)
    if a.command == "units":
        return cmd_units(cfg, a)
    if a.command == "rescore":
        return cmd_rescore(cfg, a)
    if a.command == "unlock":
        return cmd_unlock(cfg, a)
    if a.command == "saves":
        return cmd_saves(cfg, a)
    return 2


if __name__ == "__main__":
    sys.exit(main())
