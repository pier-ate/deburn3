"""The proof: build the game's file from nothing and compare its SHA-1 with the original's. Only when it differs, find out why.

usage: python tools/fullbuild.py NAME [--inventory] [--keep] [--dirty] [--jobs N]        output: build/links/NAME/
exit code: 0 the original's SHA-1, 1 another one, 2 no result (something did not compile, no memory, a step failed)

 1. compile every file, and link once to learn what the objects lack (ltcgfull.py --prepare);
 2. make the file (finallink.py), starting from what the last proven build found out (config/finallink_steers.json);
 3. compare the SHA-1. The original's: done, every function and every address is proven with it.
Another SHA-1:
 4. compare every function in the whole-program link, and search the symbol pads that settle ties between equal choices (tiepads.py);
 5. make the file again, with the pads found; if that was not it, once more without the steers file;
 6. still another: finaldiff.py says what differs. Everything is kept for a look.

--inventory  also count what is built from source and what is copied (finaldiff.py, imagestatus.py), for the maps in docs/images
--keep       keep the objects and the linked files of a proven build (some 200 MB)
--dirty      build although src/, include/, harness/, config/ or tools/ have uncommitted changes
The sources must not change while it runs; it says so if they did. Every step has a time limit. One at a time: the linker needs some 2 GB of memory.
"""
import argparse
import ctypes
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
from xbe_finalize import TARGET_SHA1  # noqa: E402

ROOT = repo_paths.ROOT
STEERS = os.path.join(ROOT, "config", "finallink_steers.json")
SOURCES = ("src", "include", "harness", "config", "tools")
PORT_TOOLS = "tools/port"       # the PC version's tools: no part of this build uses them (test_fullbuild.py), so they may change meanwhile
FINAL = ("--own-data", "--blob-libs", "--fill-missing", "--own-inits", "--own-rw")
MEMORY = 2.3        # GB the linker needs


def free_gb():
    class Status(ctypes.Structure):
        _fields_ = [("length", ctypes.c_ulong), ("load", ctypes.c_ulong)] + [(n, ctypes.c_ulonglong) for n in (
            "total", "free", "total_page", "free_page", "total_virtual", "free_virtual", "extended")]
    s = Status()
    s.length = ctypes.sizeof(s)
    ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(s))
    return s.free / 2 ** 30


def wait_memory(minutes=15):
    for i in range(minutes * 6):
        if free_gb() >= MEMORY:
            return
        if not i:
            print(f"waiting for memory: {free_gb():.1f} GB free, {MEMORY} needed", flush=True)
        time.sleep(10)
    stop(f"only {free_gb():.1f} GB of memory free after {minutes} minutes")


def stop(why):
    print("STOPPED: " + why, flush=True)
    sys.exit(2)


class Build:
    def __init__(self, name, jobs):
        self.dir = os.path.join(ROOT, "build", "links", name)
        self.name, self.jobs, self.times = name, jobs, []

    def path(self, *p):
        return os.path.join(self.dir, *p)

    def step(self, title, log, minutes, tool, *args, env=None):
        """run tools/<tool> with its output in <log>; -> (exit code, output)"""
        t0 = time.time()
        with open(self.path(log), "w", encoding="utf-8") as f:
            p = subprocess.Popen([sys.executable, "-X", "utf8", os.path.join(ROOT, "tools", tool), *map(str, args)], cwd=ROOT, stdout=f,
                                 stderr=subprocess.STDOUT, env=dict(os.environ, **(env or {})))
            try:
                rc = p.wait(minutes * 60)
            except subprocess.TimeoutExpired:       # with the compilers and linkers it started
                subprocess.run(["taskkill", "/F", "/T", "/PID", str(p.pid)], capture_output=True)
                rc = -1
        took = time.time() - t0
        self.times.append((title, took))
        print(f"{title}: {took / 60:.1f} min" + (f", stopped after {minutes} minutes" if rc == -1 else f", exit code {rc}" if rc else ""), flush=True)
        with open(self.path(log), encoding="utf-8", errors="replace") as f:
            return rc, f.read()

    def final(self, title, snapshot, out, steers):
        """make the file from a snapshot, starting from the steers file if one is given; -> True when it has the original's SHA-1"""
        wait_memory()
        self.step(title, out + ".log", 60, "finallink.py", "--snapshot", snapshot, "--out", self.path(out), *FINAL,
                  *(["--steers", steers] if steers else []), env={"B3_HEADER_CONSTS": "1"})
        sha = sha1(self.path(out, "default.final.xbe"))
        print(f"  SHA-1 {sha or 'not compared: the file differs in more than the header, or the link failed'}"+ (" = the original's" if sha == TARGET_SHA1 else ""), flush=True)
        return sha == TARGET_SHA1


def sha1(path):
    if not os.path.exists(path):
        return None
    with open(path, "rb") as f:
        return hashlib.sha1(f.read()).hexdigest()


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace").stdout


def state():
    """what was built: the commit, the uncommitted changes to the sources, and the sources' files in the commit (a commit of documents changes none)"""
    files = [ln for ln in git("ls-tree", "-r", "HEAD", "--", *SOURCES).splitlines() if not ln.split("\t")[-1].startswith(PORT_TOOLS)]
    return git("rev-parse", "HEAD").strip(), git("diff", "HEAD", "--", *SOURCES, f":(exclude){PORT_TOOLS}*"), files


def tie_pads(log):
    """the pads tiepads.py proved, from its output; None when it proved none"""
    m = re.findall(r"^PROVEN by the relink: (\S+)", log, re.M)
    return None if not m else "" if m[-1] == "none" else m[-1]


def saved(found, pads):
    """the steers file's text for what a proven link found"""
    return json.dumps(dict(found, tie_pads=pads), indent=0) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name")
    ap.add_argument("--inventory", action="store_true")
    ap.add_argument("--keep", action="store_true")
    ap.add_argument("--dirty", action="store_true")
    ap.add_argument("--jobs", type=int, default=4)
    a = ap.parse_args()
    if not re.fullmatch(r"\w+", a.name):
        ap.error("NAME: letters, digits and _")
    b, before = Build(a.name, a.jobs), state()
    if os.path.exists(b.dir):
        stop(f"{b.dir} exists")
    if before[1] and not a.dirty:
        stop("uncommitted changes in " + ", ".join(SOURCES) + " (--dirty builds them)")
    os.makedirs(b.dir)
    print(f"building {before[0][:9]}" + (" with uncommitted changes" if before[1] else ""), flush=True)

    pads = None
    if os.path.exists(STEERS):
        with open(STEERS, encoding="utf-8") as f:
            pads = json.load(f).get("tie_pads", "")
    full = b.path("full")
    env = {"B3_LTCGFULL_OUT": full, "B3_HEADER_CONSTS": "1", "B3_LTCGFULL_ROOT_ORDER": "1"}
    if pads is not None:
        env["B3_LTCGFULL_PAD"] = pads
    wait_memory()
    for _ in range(2):          # a second time for the compiler's passing errors (C1083 Permission denied, LNK1257)
        rc, log = b.step("compile and first link", "full.log", 45, "ltcgfull.py", "--prepare", "--jobs", a.jobs, env=env)
        if not rc:
            break
    else:
        print("\n".join([ln for ln in log.splitlines() if "error" in ln][:12] or log.splitlines()[-8:]))
        stop("not everything compiled")
    out = "own"
    ok = b.final("the game's file", full, out, STEERS)

    if not ok:
        wait_memory()
        _rc, log = b.step("compare every function", "compare.log", 45, "ltcgfull.py", "--relink", "--jobs", a.jobs, env=env)
        print("  " + "\n  ".join([ln for ln in log.splitlines() if ln.startswith("ltcg-full:")] or ["no comparison"]))
        wait_memory()
        name = "tiepads_" + a.name
        _rc, log = b.step("search the symbol pads", "tiepads.log", 90, "tiepads.py", "auto", full, "--name", name, "--limit", 1500, env=env)
        print("  " + "\n  ".join(log.splitlines()[-1:]))
        found, relinked, snapshot = tie_pads(log), os.path.join(ROOT, "build", "relink", name), full
        if found is not None:
            first = b.path(out, "steers.json")      # what the first try found is newer than the last build's
            pads, snapshot, out = found, relinked, "own_pads"
            ok = b.final("the game's file, other pads", snapshot, out, first if os.path.exists(first) else STEERS)
        if not ok:
            out = "own_nosteers"
            ok = b.final("the game's file, nothing taken over from earlier builds", snapshot, out, None)

    if a.inventory or not ok:
        _rc, log = b.step("what differs", "finaldiff.log", 15, "finaldiff.py", "--dir", b.path(out))
        print("\n".join("  " + ln[:200] for ln in log.splitlines()[-(3 if ok else 40):]))
    if a.inventory and ok:
        _rc, log = b.step("what is copied", "imagestatus.log", 10, "imagestatus.py", "--dir", b.path(out), "--out", b.path("imagestatus.json"))
        print("\n".join("  " + ln[:200] for ln in log.splitlines()[-18:]))
    print(f"{sum(t for _n, t in b.times) / 60:.1f} minutes")
    if state()[1:] != before[1:]:
        print("WARNING: the sources changed during the build; the result belongs to neither state")
        return 2
    if not ok:
        print(f"NOT THE ORIGINAL'S SHA-1. Look at {b.dir}")
        return 1
    print(f"PROVEN: {before[0][:9]}" + (" with uncommitted changes" if before[1] else "") + f" gives the original's SHA-1 {TARGET_SHA1}\n"
          "(not every byte is built from source: python tools/imagestatus.py counts what is copied from the original)")
    with open(b.path(out, "steers.json"), encoding="utf-8") as f:
        new = saved(json.load(f), pads if pads is not None else "")
    old = open(STEERS, encoding="utf-8").read() if os.path.exists(STEERS) else ""
    if new != old:
        with open(STEERS, "w", encoding="utf-8", newline="\n") as f:
            f.write(new)
        print("config/finallink_steers.json is new: commit it with the build's result")
    if not a.keep:
        shutil.copyfile(b.path(out, "default.final.xbe"), b.path("default.final.xbe"))
        for d in (full, *(b.path(o) for o in ("own", "own_pads", "own_nosteers")), os.path.join(ROOT, "build", "relink", "tiepads_" + a.name)):
            shutil.rmtree(d, ignore_errors=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
