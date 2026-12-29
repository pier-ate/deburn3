"""Boot an XBE (or an XISO) in xemu under its GDB stub and report traps, crashes and where the CPU is.

usage: python tools/xemurun.py build/mvp/default.retail.xbe [--timeout 120] [--stops 5] [--map build/mvp/default.map]
       python tools/xemurun.py C:/Tools/b3.xiso --timeout 60          # an image as is (e.g. the original game)

An .xbe argument is first put into C:/Tools/b3_mvp.xiso by tools/xisopatch.py. xemu (C:/Tools/xemu) starts paused
with its GDB stub (`-gdb tcp::PORT -S`) and a copy of xemu.toml whose dvd_path points at the image. A minimal GDB
remote-serial-protocol client (no gdb needed) sets breakpoints and continues:
  - the XBE entry point (from the map) -> once the title is loaded: the kernel's KeBugCheck/KeBugCheckEx (from the
    kernel export table in guest memory) and the IDT handlers of #DE #UD #GP #PF (IDT base from the QEMU monitor,
    through qRcmd);
  - _MvpTrap (tools/mvplink.py trap stubs): the trap id/name come from the stub's return address and its pushed
    string pointer ([esp] = stub+10, [esp+4] = name).
On every stop it prints one line (kind, EIP, symbol, a few registers/stack dwords) and saves a screenshot of the
xemu window (only that window) to build/xemurun/. Every --sample seconds without a stop it interrupts the guest and
records EIP (a hang or a crash screen shows up as EIP stuck in one place). It stops after --stops reported stops
or --timeout seconds, and always kills the xemu process tree it started (also on Ctrl-C/errors; a pid file
catches leftovers from an aborted run).

Address mapping: build XBE VA <- linker map (section:offset, mapped through the PE and XBE section tables by
name). Symbols _f_<va>/_d_<va> are the extracted original code/data, so "_f_001d7036+0x10" is original VA
0x1D7046. Trap stubs are mvp_stubs.obj; traps.csv gives id -> symbol -> original VA.
"""
import argparse
import atexit
import bisect
import csv
import ctypes
import ctypes.wintypes as wt
import json
import os
import re
import socket
import struct
import subprocess
import sys
import time
import zlib

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402
import shots as shots_mod  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
XEMU_DIR = "C:/Tools/xemu"
XEMU = os.path.join(XEMU_DIR, "xemu.exe")
PIDFILE = os.path.join(ROOT, "build", "xemurun", "xemu.pid")
OUTDIR = os.path.join(ROOT, "build", "xemurun")
RNG_STATES_JSON = os.path.join(ROOT, "tools", "rng_states.json")   # --seed-rng: every RNG state, per build
KERNEL_BASE = 0x80010000
KERNEL_EXPORTS = {95: "KeBugCheck", 96: "KeBugCheckEx", 49: "HalReturnToFirmware"}
# Kernel code that runs hot during boot. QEMU (TCG) translates every block on a page holding a breakpoint one
# instruction at a time, so a breakpoint on such a page slows the busy loop there ~40x. mvploop33: the
# HalReturnToFirmware bp (0x80015299) shared page 0x80015000 with KeStallExecutionProcessor (0x800153A0), and the
# NIC PHY reset in XNetStartup (6000 x 550 us stalls) took 44-67 s instead of 1.1 s: the "slow black boot".
HOT_KERNEL_EXPORTS = {151: "KeStallExecutionProcessor"}
VECTORS = {0x00: "#DE", 0x06: "#UD", 0x0D: "#GP", 0x0E: "#PF"}
RACE_CLOCK = 0x60EA20      # the original's g_worldTime = g_raceClock.m_time (game-time events, agent 51)
SWAP_WATCH = 0x4D1FDC      # g_game.randomB: CB3Game::Update 0x165F0 writes it first thing every Swap ...
SWAP_WATCH_EIP = 0x1661D   # ... at 0x16617 (the stop reports the next instruction); other writers are ignored
RW_SHOT_SETTLE_S = 0.3     # a game-time shot: the guest stopped, let xemu's window show the last flipped frame
ERRCODE = {0x0D, 0x0E}


# ---------------------------------------------------------------- process control (always kill what we started)
def kill_tree(pid):
    subprocess.run(["taskkill", "/PID", str(pid), "/T", "/F"], capture_output=True)


def run_suffix(xiso, port):
    """Scopes a run's pid file, HDD copy and toml: per --xiso image, and per GDB port on the default image
    (2026-10-09: two rounds ran the original at once with the default --xiso; one run's cleanup killed the
    other's xemu and the HDD copy was locked)."""
    stem = os.path.splitext(os.path.basename(xiso))[0]
    return f"_p{port}" if stem == "b3_mvp" else "_" + stem


def pidfile_for(xiso, port):
    """One pid file per run scope (run_suffix), so parallel runs never touch each other's xemu."""
    return os.path.join(OUTDIR, f"xemu{run_suffix(xiso, port)}.pid")


def kill_leftover(pidfile=PIDFILE):
    """Kill the leftover xemu of an aborted run on the same image (only if that pid is still an xemu.exe)."""
    if os.path.exists(pidfile):
        try:
            pid = int(open(pidfile).read().strip())
            r = subprocess.run(["tasklist", "/FI", f"PID eq {pid}", "/NH"], capture_output=True, text=True)
            if "xemu.exe" in r.stdout.lower():
                kill_tree(pid)
        except ValueError:
            pass
        os.remove(pidfile)


def kill_all_xemu():
    subprocess.run(["taskkill", "/IM", "xemu.exe", "/T", "/F"], capture_output=True)


# ---------------------------------------------------------------- map / symbols
class Symbols:
    def __init__(self, mapf, exe, xbe):
        secs = pe_sections(exe)
        xs = {s["name"]: s["va"] for s in Xbe(xbe).sections}
        self.sec_va = {i + 1: xs[n] for i, n in enumerate(secs) if n in xs}
        self.addrs, self.names = [], []
        self.by_name = {}
        rx = re.compile(r"^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+[0-9a-f]{8}\s+(?:f\s+)?(.*)$")
        for line in open(mapf, encoding="latin1"):
            m = rx.match(line)
            if not m:
                continue
            sec, off = int(m.group(1), 16), int(m.group(2), 16)
            if sec not in self.sec_va:
                continue
            va = self.sec_va[sec] + off
            self.addrs.append(va)
            self.names.append((m.group(3), m.group(4).strip()))
            self.by_name.setdefault(m.group(3), va)
        order = sorted(range(len(self.addrs)), key=self.addrs.__getitem__)
        self.addrs = [self.addrs[i] for i in order]
        self.names = [self.names[i] for i in order]

    def lookup(self, va):
        i = bisect.bisect_right(self.addrs, va) - 1
        if i < 0 or va - self.addrs[i] > 0x10000:
            return f"{va:#x}"
        name, obj = self.names[i]
        off = va - self.addrs[i]
        m = re.match(r"_[fd]_([0-9a-f]{8})$", name)
        s = f"{name}+{off:#x}"
        if m:
            s += f" (orig {int(m.group(1), 16) + off:#x})"
        return f"{s} [{obj}]"


def pe_sections(exe):
    d = open(exe, "rb").read(0x1000)
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    n, so = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    o = pe + 24 + so
    return [d[o + 40 * i:o + 40 * i + 8].rstrip(b"\0").decode() for i in range(n)]


def load_traps(path):
    if not os.path.exists(path):
        return {}
    return {r["symbol"]: r for r in csv.DictReader(open(path, encoding="utf-8"))}


# ---------------------------------------------------------------- trap skipping (convention from the decorated name)
PRIM = {c: 4 for c in "CDEFGHIJKM"} | {"N": 8, "O": 8}
PRIM_EXT = {"J": 8, "K": 8, "N": 4, "W": 4}


def _type(s, i, prev):
    """Parse one MSVC type code at s[i]; return (stack size or None if unknown, next index)."""
    c = s[i]
    if c.isdigit():
        k = int(c)
        # mvploop22: the parameter types inside a function-pointer type (skipped below) also enter MSVC's
        # back-reference table, so an index past `prev` usually names one of them; those are pointers/references
        # here (?Cast@CShotTree@@QAEXPBUCVec4@@P6A_NPAUCShotPick@@PAM@Z2@Z: '2' = PAUCShotPick@@).
        return (prev[k] if k < len(prev) else 4), i + 1
    if c in PRIM:
        return PRIM[c], i + 1
    if c == "X":
        return 0, i + 1
    if c == "_":
        return PRIM_EXT.get(s[i + 1]), i + 2
    if c in "PQRSAB":
        j = i + 1
        if s[j] == "E":
            j += 1
        if s[j] == "6":                       # function pointer: skip to the end of its signature
            k = s.find("Z", j)
            return (4, k + 1) if k > 0 else (None, len(s))
        _, j = _type(s, j + 1, prev)       # cv letter, then the pointee
        return 4, j
    if c in "VUTW":
        # mvploop68: a qualified name is a list of fragments ("Name@" or a one-digit name back-reference) ended by
        # '@'. "PAU2@" (CVec4 as back-reference 2) has no "@@"; the old find("@@") ran to the end of the string and
        # dropped the arguments after it: ?ApplyRamp@CCarView@@QAEXPBUCVec4@@PAU2@0@Z popped 8 instead of 12,
        # which left the caller's esp 4 off (round 66 r3: #PF in StartRaceCarCrashing's tail on a garbage racer).
        j = i + 1
        while j < len(s) and s[j] != "@":
            if s[j].isdigit():
                j += 1
            elif s[j] == "?":                  # template or special name: fall back to the first "@@"
                k = s.find("@@", j)
                if k < 0:
                    return None, len(s)
                j = k + 1
                break
            else:
                k = s.find("@", j)
                if k < 0:
                    return None, len(s)
                j = k + 1
        if j >= len(s):
            return None, len(s)
        return (4 if c == "W" else None), j + 1
    if c == "?":                               # cv-qualified by-value type
        return _type(s, i + 2, prev)
    return None, len(s)


_ORIG = None


def orig_ret_pop(va):
    """Bytes popped by the original function at `va`: the operand of the first `ret` met in a linear
    disassembly (the epilogue of LTCG code is almost always reached first). None if not found."""
    global _ORIG
    try:
        import capstone
        if _ORIG is None:
            _ORIG = Xbe(repo_paths.orig("default.xbe"))
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        for ins in md.disasm(_ORIG.read_va(va, 0x2000), va):
            if ins.mnemonic == "ret":
                return int(ins.op_str, 0) if ins.op_str else 0
    except Exception:  # noqa: BLE001 - diagnostics only
        return None
    return None


def trap_return(name):
    """(bytes the callee pops, 'this'-returning ctor?) for a decorated name, or (None, _) if unknown.
    Calls to the (non-/GL) trap stubs use the standard conventions, so the decoration is reliable."""
    try:
        m = re.match(r"_f_([0-9a-f]{8})$", name)
        if m:                                  # an undecompiled original function (blob reference)
            return orig_ret_pop(int(m.group(1), 16)), False
        if not name.startswith("?"):
            return 0, False                    # C name: cdecl
        k = name.find("@@")
        rest = name[k + 2:]
        ctor = name.startswith("??0")
        if rest[0] in "YZ":                  # global function
            conv, i = rest[1], 2
        elif rest[0] in "ABEFIJMNQRUV":      # non-static member (incl. virtual): access, cv, convention
            conv, i = rest[2], 3
        elif rest[0] in "CDKLST":            # static member: access, convention
            conv, i = rest[1], 2
        else:
            return None, ctor
        if conv == "A":                      # cdecl: the caller pops, so the argument types don't matter
            return 0, ctor                   # (mvploop13: function-pointer parameters (P6A...) defeated _type)
        udt = False
        if rest[i] == "@":                  # ctor/dtor: no return type
            i += 1
        else:
            if rest[i] == "?":
                i += 2
            udt = rest[i] in "UV"
            _, i = _type(rest, i, [])       # return type
        prev, total, inreg = [], 0, 0
        if udt:
            # mvploop68: a class returned by value (?Hermite@CKey@@QAE?AUCVec4@@...) comes back through a hidden
            # pointer, the first stack argument, which the callee pops (thiscall/stdcall) and returns in EAX
            total, ctor = 4, "hidden"
        while i < len(rest) and rest[i] not in "@Z":
            j = i
            sz, i = _type(rest, i, prev)
            if sz is None or i <= j:
                return None, ctor
            if len(prev) < 10 and i - j > 1:
                prev.append(sz)
            if conv == "I" and inreg < 2 and sz <= 4:
                inreg += 1                     # fastcall: the first two dword-or-smaller arguments ride in ECX/EDX
                continue
            total += sz
        return (0 if conv == "A" else total), ctor
    except (IndexError, ValueError):
        return None, False


# ---------------------------------------------------------------- GDB remote serial protocol
class Gdb:
    def __init__(self, port, timeout=60):
        t0 = time.time()
        while True:
            try:
                self.s = socket.create_connection(("127.0.0.1", port), timeout=2)
                break
            except OSError:
                if time.time() - t0 > timeout:
                    raise SystemExit(f"no GDB stub on port {port}")
                time.sleep(0.5)
        self.s.settimeout(None)
        self.buf = b""

    def _recv(self, n=4096):
        d = self.s.recv(n)
        if not d:
            raise ConnectionError("gdb stub closed")
        self.buf += d

    def read_packet(self, timeout=None):
        self.s.settimeout(timeout)
        try:
            while True:
                i = self.buf.find(b"$")
                if i >= 0:
                    j = self.buf.find(b"#", i)
                    if j >= 0 and len(self.buf) >= j + 3:
                        pkt = self.buf[i + 1:j]
                        self.buf = self.buf[j + 3:]
                        self.s.sendall(b"+")
                        return unescape(pkt).decode("latin1")
                self._recv()
        finally:
            self.s.settimeout(None)

    def send(self, data):
        pkt = data.encode("latin1")
        self.s.sendall(b"$" + pkt + b"#%02x" % (sum(pkt) & 0xFF))

    def cmd(self, data, timeout=10):
        self.send(data)
        return self.read_packet(timeout)

    def regs(self):
        r = bytes.fromhex(self.cmd("g"))
        v = struct.unpack_from("<16I", r)
        return dict(zip("eax ecx edx ebx esp ebp esi edi eip eflags cs ss ds es fs gs".split(), v))

    def mem(self, va, n):
        out = b""
        while n > 0:
            k = min(n, 0x400)
            r = self.cmd(f"m{va:x},{k:x}")
            if not r or r.startswith("E"):
                return out or None
            out += bytes.fromhex(r)
            va += k
            n -= k
        return out

    def dword(self, va):
        b = self.mem(va, 4)
        return struct.unpack("<I", b)[0] if b and len(b) == 4 else None

    def cstr(self, va, n=200):
        b = self.mem(va, n)
        return b.split(b"\0")[0].decode("latin1") if b else None

    def bp(self, va, on=True):
        return self.cmd(f"{'Z' if on else 'z'}0,{va:x},1")

    def monitor(self, text):
        self.send("qRcmd," + text.encode().hex())
        out = ""
        while True:
            p = self.read_packet(10)
            if p.startswith("O") and p != "OK":
                out += bytes.fromhex(p[1:]).decode("latin1", "replace")
            else:
                return out, p

    def resume(self, eip, bps):
        """Continue; a breakpoint at EIP is lifted for one single step first (the stub would re-hit it).
        A step can stop without retiring the instruction (an interrupt taken first), leaving EIP on the
        breakpoint: re-armed, it reported the same call twice (2026-10-13, SetWorldCarNumbers #1/#2 at
        5.9s with identical registers), so step until EIP moves (at most 4 tries)."""
        if eip in bps:
            self.bp(eip, False)
            for _ in range(4):
                self.send("s")
                self.read_packet(30)
                if self.regs()["eip"] != eip:
                    break
            self.bp(eip, True)
        self.send("c")

    def interrupt(self):
        self.s.sendall(b"\x03")


def unescape(p):
    out, i = bytearray(), 0
    while i < len(p):
        c = p[i]
        if c == 0x7D:
            out.append(p[i + 1] ^ 0x20)
            i += 2
        elif c == 0x2A and out:              # run-length encoding
            out += out[-1:] * (p[i + 1] - 29)
            i += 2
        else:
            out.append(c)
            i += 1
    return bytes(out)


# ---------------------------------------------------------------- screenshot of the xemu window only
# xemu's keyboard "controller" (input.bindings.port1 = 'keyboard') reads SDL's keyboard state; SDL updates it from
# WM_KEYDOWN/WM_KEYUP with the scan code in lParam bits 16-23, so posting them to the xemu window presses a pad
# button without focusing it. Default xemu keyboard map (xemu-input.c): Return = START, A/B/X/Y = A/B/X/Y,
# arrows = d-pad, Backspace = BACK.
KEYS = {"ret": (0x0D, 0x1C), "start": (0x0D, 0x1C), "a": (0x41, 0x1E), "b": (0x42, 0x30), "x": (0x58, 0x2D),
        "y": (0x59, 0x15), "up": (0x26, 0x48), "down": (0x28, 0x50), "left": (0x25, 0x4B),
        "right": (0x27, 0x4D), "back": (0x08, 0x0E),
        # xemu's default keyboard map also has the triggers (W = left, O = right) and the left stick (E/S/D/F =
        # up/left/down/right). B3 accelerates on the RIGHT TRIGGER (CPad::Accelerate 0x20DB0 = value[23]) and
        # brakes on the left one; A does not drive the car (mvploop19p).
        "rt": (0x4F, 0x18), "lt": (0x57, 0x11), "sup": (0x45, 0x12), "sleft": (0x53, 0x1F),
        "sdown": (0x44, 0x20), "sright": (0x46, 0x21)}


def xemu_windows(pid):
    u = ctypes.windll.user32
    found = []

    @ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
    def cb(hwnd, _):
        p = wt.DWORD()
        u.GetWindowThreadProcessId(hwnd, ctypes.byref(p))
        if p.value == pid and u.IsWindowVisible(hwnd) and u.GetWindowTextLengthW(hwnd) > 0:
            found.append(hwnd)
        return True
    u.EnumWindows(cb, 0)
    return found


FOCUS = [False]                                 # --focus: bring xemu to the front on each key press
MIN_HOLD = 0.0                                  # shortest key hold sent (s); see parse_key
RETRY_KEYS = {"start", "ret", "a"}                     # macro keys resent when the next anchor doesn't come (on_anchor)
MACRO_RETRY_S, MACRO_LAST_RETRY_S, MACRO_RETRIES = 5.0, 15.0, 2
# Cursor steps ('~SPEC==V:key', mvploop34): tap, wait CURSOR_SETTLE_S, re-read; the value must read V twice in a row
# (CURSOR_SETTLE_S apart) before the step fires; at most CURSOR_TRIES taps, then MACRO STALLED.
CURSOR_SETTLE_S, CURSOR_TRIES = 0.4, 12
OPPOSITE_KEY = {"down": "up", "up": "down", "right": "left", "left": "right"}
CURSOR_RE = re.compile(r"~(?:(\d+(?:\.\d+)?):)?(.+?)==((?:0x)?[0-9a-fA-F]+):(\w+)(?:\*([\d.]+))?$")


def send_key(pid, key, up=False):
    """Post a key-down (or key-up) for `key` (a KEYS name) to the xemu window. Never sleep between the two: while
    the guest sits at a breakpoint or trap stop, nothing runs until the loop resumes it, so a blocking hold froze
    the guest for the whole press (mvp_loop7: no button ever reached XInputGetState in runs with breaks/traps)."""
    vk, sc = KEYS[key]
    u = ctypes.windll.user32
    u.PostMessageW.argtypes = [wt.HWND, wt.UINT, wt.WPARAM, wt.LPARAM]
    ext = 0x01000000 if key in ("up", "down", "left", "right") else 0
    for hwnd in xemu_windows(pid):
        if up:
            u.PostMessageW(hwnd, 0x0101, vk, 1 | (sc << 16) | ext | 0xC0000000)    # WM_KEYUP
        else:
            # mvploop8: presses were dropped in some runs (the window had lost keyboard focus, which makes SDL
            # reset its key state), so xemu's window was brought to the front first. That steals focus from the
            # user's own windows on every press, so since 2026-10-09 it is opt-in (--focus); the anchored macro
            # replay re-posts held keys every 0.1 s and stalls cleanly if a press is lost.
            if FOCUS[0]:
                try:
                    u.SetForegroundWindow(hwnd)
                except Exception:
                    pass
            u.PostMessageW(hwnd, 0x0100, vk, 1 | (sc << 16) | ext)                 # WM_KEYDOWN
    return True


def screenshot(pid, path):
    u, g = ctypes.windll.user32, ctypes.windll.gdi32
    try:
        u.SetProcessDPIAware()
    except Exception:
        pass
    found = []
    pids = {pid}

    @ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
    def cb(hwnd, _):
        p = wt.DWORD()
        u.GetWindowThreadProcessId(hwnd, ctypes.byref(p))
        if p.value in pids and u.IsWindowVisible(hwnd) and u.GetWindowTextLengthW(hwnd) > 0:
            found.append(hwnd)
        return True
    u.EnumWindows(cb, 0)
    if not found:
        return None
    r = wt.RECT()
    u.GetWindowRect(found[0], ctypes.byref(r))
    w, h = r.right - r.left, r.bottom - r.top
    if w <= 0 or h <= 0:
        return None
    sdc = u.GetDC(0)
    mdc = g.CreateCompatibleDC(sdc)
    bmp = g.CreateCompatibleBitmap(sdc, w, h)
    g.SelectObject(mdc, bmp)
    # PrintWindow renders the window itself (correct even when other windows overlap it); BitBlt from the screen
    # is the fallback
    if not u.PrintWindow(found[0], mdc, 2):
        g.BitBlt(mdc, 0, 0, w, h, sdc, r.left, r.top, 0x00CC0020)
    bi = struct.pack("<IiiHHIIiiII", 40, w, -h, 1, 32, 0, 0, 0, 0, 0, 0)
    buf = ctypes.create_string_buffer(w * h * 4)
    g.GetDIBits(mdc, bmp, 0, h, buf, bi, 0)
    g.DeleteObject(bmp)
    g.DeleteDC(mdc)
    u.ReleaseDC(0, sdc)
    raw = buf.raw
    if path.lower().endswith(".jpg"):           # JPEG (default since 2026-10-11: PNGs filled the disk)
        from PIL import Image
        Image.frombuffer("RGB", (w, h), raw, "raw", "BGRX", 0, 1).save(path, quality=85)
        return path
    try:                                        # PNG through PIL when it is there (--shot-at: lossless, fast)
        from PIL import Image
        Image.frombuffer("RGB", (w, h), raw, "raw", "BGRX", 0, 1).save(path)
        return path
    except ImportError:
        pass
    rows = b"".join(b"\0" + bytes(px for i in range(0, w * 4, 4) for px in (raw[y * w * 4 + i + 2], raw[y * w * 4 + i + 1], raw[y * w * 4 + i]))
                    for y in range(h))
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + \
        chunk(b"IDAT", zlib.compress(rows, 6)) + chunk(b"IEND", b"")
    open(path, "wb").write(png)
    return path


def chunk(t, d):
    return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)


def child_pids(pid):
    r = subprocess.run(["wmic", "process", "where", f"ParentProcessId={pid}", "get", "ProcessId"],
                       capture_output=True, text=True)
    return {int(x) for x in r.stdout.split() if x.isdigit()}


# ---------------------------------------------------------------- kernel / IDT discovery
def kernel_exports(gdb, exports=None):
    exports = KERNEL_EXPORTS if exports is None else exports
    hdr = gdb.mem(KERNEL_BASE, 0x400)
    if not hdr or hdr[:2] != b"MZ":
        return {}
    pe = struct.unpack_from("<I", hdr, 0x3C)[0]
    exp_rva = struct.unpack_from("<I", hdr, pe + 0x78)[0]
    ed = gdb.mem(KERNEL_BASE + exp_rva, 40)
    base, nfun, _, funcs = struct.unpack_from("<IIII", ed, 16)
    tab = gdb.mem(KERNEL_BASE + funcs, nfun * 4)
    out = {}
    for ordn, name in exports.items():
        i = ordn - base
        if tab and 0 <= i < nfun:
            out[KERNEL_BASE + struct.unpack_from("<I", tab, i * 4)[0]] = name
    return out


def idt_handlers(gdb):
    text, _ = gdb.monitor("info registers")
    m = re.search(r"IDT=\s*([0-9a-fA-F]+)\s+([0-9a-fA-F]+)", text)
    if not m:
        return {}, text
    base = int(m.group(1), 16)
    out = {}
    for v, name in VECTORS.items():
        e = gdb.mem(base + v * 8, 8)
        if e:
            lo, _, _, hi = struct.unpack("<HHHH", e)
            out[(hi << 16) | lo] = (v, name)
    return out, text


# ---------------------------------------------------------------- input macros (record / replay)
# Anchors: a key press is timed from the most recent "anchor", never from the wall clock (our build's boot time
# varies by +-40 s). Two kinds:
#   ('screen', value) - a write of `value` to g_feCurrentScreen (a write watchpoint). Every screen activation goes
#                        through it (CScreen::MakeCurrent 0x6FC90 and the inlined SetCurrentScreen), so this is the
#                        generic screen-change anchor; value is the screen object (usually a g_screenMgr member).
#   ('bp', va)         - a breakpoint on a set-up function (the title, the name keyboard, the question box and the
#                        main menu by default: pop-ups that are not screen changes).
SCREEN_VAR_SYM = "?g_frontEndShared@@3UCFrontEndShared@@A"      # p8x: the running screen is g_frontEndShared.m_screen (+0x1F0) ...
OLD_SCREEN_VAR_SYM = "?g_feCurrentScreen@@3PAXA"        # ... a global of its own in builds made before that
ORIG_SCREEN_VAR = 0x557A70                     # plain .xiso runs of the original game
ORIG_SCREENMGR = 0x559390
DEFAULT_ANCHORS = [                            # (map symbol in our build, original VA)
    ("?Prepare@CB3TitleScreenComponent@@QAE_NXZ", 0xEE710),            # title screen built
    ("?SetupTable@CB3OnScreenKeyboardComponent@@QAEXXZ", 0xCE2B0),     # name keyboard laid out
    ("?Open@CB3ProfileMessageBoxComponent@@QAEX_NHPBGHH@Z", 0xD0890),   # yes/no question box
    ("?PrepareMainMenuPage@@YGXPAVCScreenMgr@@@Z", 0x77DC0),             # main menu
]
# A macro recorded on the original (tools/xemurecord.py C:/Tools/b3.xiso) names its anchors by original address;
# replayed on our build they are translated to our map symbols (screens: g_screenMgr + the same member offset).
SCREENMGR_SYM = "?g_screenMgr@@3VCScreenMgr@@A"
ORIG_ANCHOR_SYMS = {f"{o:#x}": s for s, o in DEFAULT_ANCHORS + [
    ("?PreparePlayerCamera@@YAXPAX@Z", 0x1674B0),         # race start (player-flow reset)
]}
MACRO_HDD_BASE = os.path.join(XEMU_DIR, "hdd_macro_base.qcow2")   # pinned save state for macros (never written)
MACRO_HDD_RUN = os.path.join(XEMU_DIR, "hdd_run.qcow2")           # per-run copy


def screen_members():
    """g_screenMgr member offset -> 'm_sXXXX C_vt_...' from include/frontend/screenmgr.h (labels only)."""
    out = {}
    try:
        for m in re.finditer(r"^\s*(C_vt_\w+)\s+m_s([0-9A-F]{4})\s*;", open(
                os.path.join(ROOT, "include", "frontend", "screenmgr.h"), encoding="latin1").read(), re.M):
            out[int(m.group(2), 16)] = f"m_s{m.group(2)} {m.group(1)}"
    except OSError:
        pass
    return out


def read_keys_file(path):
    """A .keys file -> list of tokens ('T:key*H', '@SPEC[:N]', '+T:key*H'); '#' starts a comment."""
    toks = []
    for line in open(path, encoding="utf-8"):
        toks += [t for t in re.split(r"[\s,]+", line.split("#", 1)[0]) if t]
    return toks


def split_n(spec):
    """'SPEC:N' -> (SPEC, N); N defaults to 1."""
    s, sep, n = spec.rpartition(":")
    return (s, int(n)) if sep and n.isdigit() else (spec, 1)


class KeyRecorder:
    """Polls GetAsyncKeyState for the xemu pad keys only (xemu's default keyboard map), and only while an xemu
    window is the foreground window. No hook is installed and no other key is ever read."""
    VKS = {"start": 0x0D, "a": 0x41, "b": 0x42, "x": 0x58, "y": 0x59, "up": 0x26, "down": 0x28, "left": 0x25,
           "right": 0x27, "back": 0x08,
           "rt": 0x4F, "lt": 0x57}             # triggers: O = right (accelerate), W = left (brake); names as in KEYS

    def __init__(self, pid):
        self.pid = pid
        self.held = {}                          # key -> press record (dict)
        self.u = ctypes.windll.user32
        self.u.GetAsyncKeyState.restype = ctypes.c_short
        self.u.GetForegroundWindow.restype = wt.HWND

    def xemu_focused(self):
        h = self.u.GetForegroundWindow()
        if not h:
            return False
        p = wt.DWORD()
        self.u.GetWindowThreadProcessId(h, ctypes.byref(p))
        return p.value == self.pid

    def poll(self, now):
        """-> (new presses [(key, t)], released [(key, t)])."""
        downs, ups = [], []
        if not self.xemu_focused():             # focus lost: SDL releases everything too
            for k in list(self.held):
                ups.append((k, now))
                del self.held[k]
            return downs, ups
        for k, vk in self.VKS.items():
            pressed = bool(self.u.GetAsyncKeyState(vk) & 0x8000)
            if pressed and k not in self.held:
                self.held[k] = now
                downs.append((k, now))
            elif not pressed and k in self.held:
                del self.held[k]
                ups.append((k, now))
        return downs, ups


class MacroLog:
    """Anchor events and key presses of a recording; writes the .keys file (rewritten after every change)."""

    def __init__(self, path, header):
        self.path, self.header = path, header
        self.events = []                        # [time, key, spec, label, shot]
        self.presses = []                       # [event index or -1, t_down, key, hold or None]
        self.open = {}

    def event(self, t, key, spec, label, shot):
        self.events.append([t, key, spec, label, shot])

    def down(self, k, t):
        self.presses.append([len(self.events) - 1, t, k, None])
        self.open[k] = self.presses[-1]

    def up(self, k, t):
        p = self.open.pop(k, None)
        if p:
            p[3] = t - p[1]

    def write(self, t0, now):
        with_keys = {p[0] for p in self.presses if p[0] >= 0}
        kept = sorted(with_keys | ({len(self.events) - 1} if self.events else set()))
        lines = list(self.header)
        for p in (p for p in self.presses if p[0] < 0):
            lines.append(f"{p[1] - t0:.2f}:{p[2]}*{max(0.1, p[3] if p[3] is not None else now - p[1]):.2f}"
                         "    # before the first anchor: from the start of the run")
        prev = -1
        for step, j in enumerate(kept, 1):
            t, key, spec, label, shot = self.events[j]
            n = sum(1 for e in self.events[prev + 1:j + 1] if e[1] == key)
            lines.append(f"@{spec}:{n}    # step {step}: {label}" + (f"  shot={shot}" if shot else ""))
            for p in (p for p in self.presses if p[0] == j):
                hold = p[3] if p[3] is not None else now - p[1]
                lines.append(f"+{p[1] - t:.2f}:{p[2]}*{max(0.1, hold):.2f}")
            prev = j
        tmp = self.path + ".tmp"
        open(tmp, "w", encoding="utf-8").write("\n".join(lines) + "\n")
        os.replace(tmp, self.path)


# ---------------------------------------------------------------- main loop
def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("image", help=".xbe (patched into --xiso) or .xiso")
    ap.add_argument("--timeout", type=float, default=120)
    ap.add_argument("--stops", type=int, default=5, help="stop after this many reported stops")
    ap.add_argument("--map", default=os.path.join(ROOT, "build", "mvp", "default.map"))
    ap.add_argument("--exe", default=os.path.join(ROOT, "build", "mvp", "default.exe"))
    ap.add_argument("--traps", default=os.path.join(ROOT, "build", "mvp", "traps.csv"))
    ap.add_argument("--xiso", default="C:/Tools/b3_mvp.xiso")
    ap.add_argument("--port", type=int, default=1234)
    ap.add_argument("--shots", default=None, help="START:EVERY - screenshot the window every EVERY s from START s "
                    "(no guest interrupt; works while traps/breaks keep the stub busy)")
    ap.add_argument("--sample", type=float, default=10, help="interrupt and record EIP every N s without a stop")
    ap.add_argument("--no-pf", action="store_true", help="don't break on page faults")
    ap.add_argument("--no-kernel-bps", action="store_true",
                    help="set no breakpoints on the kernel exports and IDT fault handlers (mvploop33: a QEMU "
                         "breakpoint makes every TB on its page single-instruction, which slowed kernel busy "
                         "loops sharing that page ~40x)")
    ap.add_argument("--continue-faults", action="store_true", help="report faults but keep running")
    ap.add_argument("--skip-traps", action="store_true",
                    help="at a trap, return 0 to the caller (cdecl-style: only safe for no-argument callers)")
    ap.add_argument("--max-skips", type=int, default=100000)
    ap.add_argument("--sample-float", action="append", default=[],
                    help="at each --sample interrupt, print this dword as a float (map symbol or 0xVA; repeatable), e.g. "
                         "the world clock ?g_worldTime@@3MA to measure guest speed without per-frame breaks (mvploop21)")
    ap.add_argument("--no-key-shots",action="store_true",
                    help="no screenshot at each key-down (its PrintWindow stalls xemu's UI ~0.5 s; with the guest at full "
                         "speed (--silence-traps) that stretched a 0.15 s d-pad tap into menu auto-repeat: mvploop21)")
    ap.add_argument("--silence-traps",type=int, default=20, metavar="N",
                    help="with --skip-traps: after a trap stub was skipped N times, patch the stub in guest memory into "
                         "a native 'mov eax,<ret>; ret <pop>' (same convention logic as the skip), so it never stops the "
                         "guest again (mvploop21; 0 = never silence). Each silenced trap is logged once and listed at the end")
    ap.add_argument("--count-silenced", action="store_true",
                    help="trap census (mvploop44): a silenced stub also counts its later hits, 'inc dword [name]' in "
                         "front of the return (the counter overwrites the first dword of the trap's name string, no "
                         "longer needed once silenced). At the end prints 'trap census' rows: total hits, first-hit "
                         "time, silencing time, for every trap hit")
    ap.add_argument("--snapshot", action="append", default=[],
                    help="at the first --break hit, save guest memory <0xVA>:<0xLEN>:<path> (repeatable; e.g. the "
                         "original's .data at its _main 0x156400, after the static initialisers: mvplink --xcu-snapshot)")
    ap.add_argument("--trap-shots", action="store_true", help="screenshot at every trap too (default: faults/end only)")
    ap.add_argument("--break", dest="brk", action="append", default=[],
                    help="log registers at this address (0xVA or map symbol) and continue (repeatable)")
    ap.add_argument("--arm-at", type=float, default=0, help="set the --break breakpoints only after this many seconds "
                    "(the guest runs at full speed before; for per-frame breaks in a late window)")
    ap.add_argument("--keys-from", default=None,
                    help="SPEC[:N]: --keys times count from the Nth hit of SPEC (0xVA or map symbol; e.g. the title "
                         "screen's set-up), so a key sequence survives our build's variable boot time (mvploop9)")
    ap.add_argument("--arm-after", default=None, help="SPEC[:N]: set the --break breakpoints at the Nth hit of SPEC")
    ap.add_argument("--break-bt", type=int, default=0, help="with each logged --break hit, print N backtrace frames")
    ap.add_argument("--break-log", type=int, default=3, help="log the first N hits of each --break (then every 50th)")
    ap.add_argument("--watch", action="append", default=[],
                    help="write watchpoint on a dword (0xVA), set at the entry point; logs eip/regs and continues")
    ap.add_argument("--skip-null-calls", type=int, default=0,
                    help="N: a #PF at eip=0 (a call through a null function pointer) returns to the caller with "
                         "eax=0, up to N times (logged; for HUD draw callbacks a trapped set-up left null, mvploop23)")
    ap.add_argument("--trap-ret", action="append", default=[],
                    help="with --skip-traps: <name-substring>=<value> returns this EAX from matching skipped traps "
                         "(e.g. a polled step function that must report done to get past it)")
    ap.add_argument("--keys", default="",
                    help="T:KEY[*HOLD][,...] - press a pad button at T seconds (held HOLD s, default 0.15) (KEY: start a b x y up down left right "
                         "back); binds the keyboard to port 1")
    ap.add_argument("--dump", action="append", default=[],
                    help="at a fault/break, dump memory: [*]<0xVA|map-symbol[+0xN]|reg[+0xN]>[@0xM][:dwords] "
                         "(* = read the dword there as the address; @0xM = then add M, e.g. *esp+0x4@0xb0:4 = "
                         "field +0xB0 of the object passed at [esp+4]; repeatable)")
    ap.add_argument("--keys-file", default=None,
                    help="replay a recorded macro (.keys: T:key / @ANCHOR[:N] / +T:key*HOLD tokens, # comments); "
                         "each step waits for its anchor, see --macro-timeout")
    ap.add_argument("--macro-timeout", type=float, default=None,
                    help="end the run with 'MACRO STALLED' if a step's anchor does not fire within N s of the "
                         "previous step's last key (default 60 with --keys-file; off for --keys chains unless set)")
    ap.add_argument("--macro-first-timeout", type=float, default=300,
                    help="the same for the first anchor, counted from the start of the run (the first intro movie is up ~8 s after boot "
                         "since mvploop33; before, 30-70 s of it were a breakpoint artefact)")
    ap.add_argument("--macro-then-break", action="append", default=[],
                    help="SPEC: set this --break-style breakpoint once the macro's last anchor fired (repeatable)")
    ap.add_argument("--macro-then-keys", default="",
                    help="+T:key*HOLD,... pressed after the macro's last anchor (T counts from it)")
    ap.add_argument("--poke", action="append", default=[], metavar="WHEN:MEM=VALUE",
                    help="write guest memory once (mvploop52): WHEN = race+T (T s after the macro's last anchor, the "
                         "race start), stepN+T (T s after macro step N's anchor, e.g. a race in the middle of a "
                         "longer macro) or T (s from the start of the run); MEM = BASE[+0xOFF][@0xFIELD][/SIZE] as in "
                         "cursor steps (0xVA or map symbol; SIZE 1/2/4, default 4); VALUE int (0x ok). The guest is "
                         "halted, the old value logged, VALUE written with the GDB M packet and read back. Repeatable. "
                         "E.g. --poke race+2:0x73B564=1 (the original's player numLaps: a 1-lap race). "
                         "Game time (agent 51): WHEN = [race+|stepN+]rS = race step S (the port's racestep), through a "
                         "write watchpoint on the race clock; also for --poke-repeat (rS-rS1/PER: every PER steps, "
                         "a pin), --peek (rS[-rS1/PER]), --seed-rng and --shot-at (rS/N/EVERY, EVERY in steps). See "
                         "docs/research/emulator.md 'Game-time events'")
    ap.add_argument("--poke-repeat", action="append", default=[], metavar="WHEN0-T1/PERIOD:MEM=VALUE",
                    help="--poke repeated every PERIOD s from WHEN0 ([race+|stepN+]T0) to T1 (same base), e.g. "
                         "--poke-repeat race+5-1200/1:0x73B8A0/2=1 (the player's finishing place held at 1st, as the "
                         "port's held B3_POKE)")
    ap.add_argument("--seed-rng", action="append", default=[], metavar="WHEN[=NAME,..]",
                    help="pin every RNG state listed in tools/rng_states.json (original VAs, or our map symbols for a "
                         "map build) to fixed values at WHEN = [race+|stepN+]T, as --poke does (guest halted, old "
                         "value logged, written, read back); =NAME,.. limits it to those table rows. Repeatable. "
                         "E.g. --seed-rng step11+1.8 --seed-rng step12+0.3 (race.keys: before the race load and "
                         "right after it). The game re-seeds some states itself while loading, so pin both before "
                         "and after the load. See docs/research/emulator.md 'RNG inventory and --seed-rng'")
    ap.add_argument("--peek", action="append", default=[], metavar="WHEN:[*]ADDR[@0xOFF][:N]",
                    help="log N dwords (default 4) of guest memory at WHEN = [race+|stepN+]T, the guest halted. ADDR is "
                         "0xVA[+0xN] or a map symbol; a leading * reads the dword there as the address first (a "
                         "pointer), @0xOFF is added after. E.g. --peek step12+30:*0x73A1A8@0x40:12 (racer 0)")
    ap.add_argument("--shot-at", action="append", default=[], metavar="WHEN[/N/EVERY]:NAME",
                    help="(tools/porttest.py) a lossless PNG of the window named NAME.png in the run directory at "
                         "WHEN = [race+|stepN+]T; /N/EVERY takes N shots EVERY s apart as NAME.0.png .. (a window of "
                         "neighbouring frames); logged as 'NAMED SHOT NAME path'")
    ap.add_argument("--snap-at", action="append", default=[], metavar="[stepN+]rS[+N]:0xVA:0xLEN:NAME",
                    help="(game time, agent 51) save guest memory VA..VA+LEN to NAME.bin in the run directory at race "
                         "step S (e.g. 0x3B2360:0x3A6CA0, the port script's `dump` range, to diff the two builds)")
    ap.add_argument("--halt-shot", action="append", default=[], metavar="WHEN:VA[#N][?MEM<op>VALUE[&..]]:NAME",
                    help="(agent 50, tools/porttest.py) a frame-exact shot: from WHEN = [race+|stepN+]T a breakpoint "
                         "at VA (e.g. CB3Game::Update 0x165F0, entered once per frame); on its Nth hit (default 1) "
                         "at which every MEM<op>VALUE condition (joined by &) holds (MEM = 0xVA[/SIZE], op one of "
                         ">= <= == != > <, unsigned; VALUE an integer or a float like 1.0f compared by its bits: "
                         "positive floats order as integers) "
                         "the window is captured while the guest is halted, then the breakpoint is lifted. The "
                         "picture is the frame presented before that hit. Logged as 'NAMED SHOT NAME path'. A step "
                         "anchored on a screen write or a breakpoint arms its T=0 shots before the guest resumes, "
                         "so the hits count from that very frame")
    ap.add_argument("--stop-after-shots", action="store_true",
                    help="end the run once every --shot-at / --halt-shot shot is taken")
    ap.add_argument("--mem-watch", action="append", default=[], metavar="SPEC",
                    help="live memory watch (tools/memwatch.py): EXPR[:TYPE[:LABEL]], e.g. 0x54FFA0+0x8E4:byte:state "
                         "or *0x4D532C+0xC. Every 1/--mem-watch-hz s the guest is halted, all watches are read in that "
                         "one stop and it continues; values go to build/memwatch/live_p<port>.json (python "
                         "tools/memwatch.py view) and changes to build/memwatch/<ts>_p<port>.log. Repeatable")
    ap.add_argument("--mem-watch-file", action="append", default=[], metavar="FILE",
                    help="watch specs from a file (one per line, # comments, 'base 0x...' lines)")
    ap.add_argument("--mem-watch-sheet", default=None, metavar="SECTION",
                    help="the *xemu* addresses of one section of docs/research/frontend-widgets-questions.md")
    ap.add_argument("--mem-watch-base", default=None, metavar="ADDR",
                    help="base for '+0xN' watch specs (an object instance; --mem-watch-sheet sets its instance)")
    ap.add_argument("--mem-watch-hz", type=float, default=4.0, help="memory watch samples per second (default 4)")
    ap.add_argument("--macro-then-stop", action="store_true", help="end the run when the macro has completed "
                    "(after its last keys)")
    ap.add_argument("--record", default=None, help="record a macro to this .keys file (use tools/xemurecord.py)")
    ap.add_argument("--anchor", action="append", default=[],
                    help="with --record: extra anchor function (map symbol or 0xVA), e.g. a screen's set-up")
    ap.add_argument("--no-default-anchors", action="store_true", help="with --record: only the screen watch and --anchor")
    ap.add_argument("--anchor-debounce", type=float, default=1.0,
                    help="hits of one anchor closer than this to its previous hit are ignored (record and replay)")
    ap.add_argument("--hdd", default=None,
                    help="boot with a fresh per-run copy of this HDD image (copied to hdd_run.qcow2; the image itself "
                         "is never written). Default with --record/--keys-file: C:/Tools/xemu/hdd_macro_base.qcow2; "
                         "otherwise the toml's hdd_path (hdd_work.qcow2) is used as is. 'work' forces that.")
    ap.add_argument("--focus", action="store_true",
                    help="bring the xemu window to the front on each key press (steals focus; default off)")
    ap.add_argument("--keyboard", action="store_true",
                    help="bind controller port 1 to the keyboard (as macros and recordings do) for hand play "
                         "(tools/play.py --keyboard); without it xemu's own input settings apply")
    ap.add_argument("--audio", action="store_true",
                    help="play xemu's sound (default: muted with SDL's dummy audio driver)")
    ap.add_argument("--keep-hdd", default=None, metavar="FILE",
                    help="after xemu exits, copy this run's HDD (with whatever the game saved) to FILE, e.g. to make "
                         "a new pinned save state. Close xemu from its window so the image is flushed. Never the "
                         "pinned base itself: pin a kept image by hand")
    a = ap.parse_args(argv)
    FOCUS[0] = a.focus
    if a.keep_hdd and os.path.abspath(a.keep_hdd).lower() == os.path.abspath(MACRO_HDD_BASE).lower():
        raise SystemExit("--keep-hdd must not be the pinned base; keep to another file and swap it in by hand")
    if a.record:
        a.sample = 1e9                          # no guest interrupts (or their screenshots) while a human plays
        if a.timeout == 120:
            a.timeout = 7200
        a.stops = max(a.stops, 1000)
    if a.keys_file and a.macro_timeout is None:
        a.macro_timeout = 60
    if a.hdd is None and (a.record or a.keys_file):
        a.hdd = MACRO_HDD_BASE
    if a.hdd == "work":
        a.hdd = None
    trap_rets = [(t.split("=", 1)[0], int(t.split("=", 1)[1], 0)) for t in a.trap_ret]

    os.makedirs(OUTDIR, exist_ok=True)
    image, xbe = a.image, None
    if image.lower().endswith(".xbe"):
        xbe = image
        import xisopatch
        image = xisopatch.patch(xbe, "C:/Tools/b3.xiso", a.xiso)
    syms = Symbols(a.map, a.exe, xbe) if xbe else None
    traps = load_traps(a.traps) if xbe else {}
    # mvploop20: a --break/--arm-after symbol that isn't an exact map name used to be dropped silently (round 19 r1
    # logged nothing for a substring). Check before xemu starts, and list the candidates.
    for opt, spec in [("--break", s) for s in a.brk] + ([("--arm-after", a.arm_after.partition(":")[0])]
                                                         if a.arm_after else []):
        if spec.startswith("0x"):
            continue
        if not syms:
            raise SystemExit(f"ERROR {opt} {spec}: symbol names need an .xbe image with a map; use 0xVA")
        if spec not in syms.by_name:
            cands = sorted(n for n in syms.by_name if spec.lower() in n.lower())
            raise SystemExit(f"ERROR {opt} {spec}: not an exact map symbol" +
                             (f"; candidates: {', '.join(cands[:12])}" + (" ..." if len(cands) > 12 else "")
                              if cands else "; no map symbol contains it"))
    memw = None                                 # --mem-watch*: the live sampler (parsed before xemu starts)
    if a.mem_watch or a.mem_watch_file or a.mem_watch_sheet:
        import memwatch
        memw = memwatch.build_sampler(a.mem_watch, a.mem_watch_file, a.mem_watch_sheet, a.mem_watch_base,
                                      a.mem_watch_hz, a.port,
                                      map_lookup=(lambda n: syms.by_name.get(n)) if syms else None)

    toml = open(os.path.join(XEMU_DIR, "xemu.toml"), encoding="utf-8").read()
    toml = re.sub(r"(?m)^dvd_path\s*=.*$", f"dvd_path = '{os.path.abspath(image)}'".replace("\\", "/"), toml)
    if "[general.updates]" not in toml:    # the update pop-up takes focus and eats the macro's key presses
        toml += "\n[general.updates]\ncheck = false\n"
    if (a.keys or a.keys_file or a.record or a.macro_then_keys or a.keyboard) and "[input.bindings]" not in toml:
        toml += "\n[input.bindings]\nport1 = 'keyboard'\n"
    # Only our own leftover (the pid file of this --xiso image) is killed; other xemu instances are left alone,
    # so two runs can share the machine with different --xiso, --port and --hdd (see emulator.md).
    pidfile = pidfile_for(a.xiso, a.port)
    kill_leftover(pidfile)
    istem = os.path.splitext(os.path.basename(a.xiso))[0]
    sfx = run_suffix(a.xiso, a.port)
    if a.hdd:              # a fixed save state: a fresh copy per run, so saves made in the run never reach the pin
        import shutil
        if not os.path.exists(a.hdd):
            raise SystemExit(f"HDD image {a.hdd} not found")
        run_hdd = MACRO_HDD_RUN.replace(".qcow2", sfx + ".qcow2")
        shutil.copyfile(a.hdd, run_hdd)
        toml = re.sub(r"(?m)^hdd_path\s*=.*$", f"hdd_path = '{os.path.abspath(run_hdd)}'".replace("\\", "/"),
                      toml)
        print(f"hdd: fresh copy of {a.hdd} -> {run_hdd}", flush=True)
    cfg = os.path.join(XEMU_DIR, f"xemu_run{sfx}.toml")
    open(cfg, "w", encoding="utf-8").write(toml)

    # Muted by default (the user's request, 2026-10-09): SDL's dummy audio driver plays nothing but consumes samples
    # at the real rate, so guest audio timing is unchanged. --audio plays sound.
    env = dict(os.environ)
    if not a.audio:
        env["SDL_AUDIODRIVER"] = "dummy"
    proc = subprocess.Popen([XEMU, "-config_path", cfg, "-gdb", f"tcp::{a.port}", "-S"], cwd=XEMU_DIR,
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=env)
    open(pidfile, "w").write(str(proc.pid))

    def cleanup():
        if a.keep_hdd:                          # a window close drops GDB a moment before the process exits
            try:
                proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                pass
        exited = proc.poll() is not None        # closed from its window (flushed) rather than killed here
        kill_tree(proc.pid)
        if os.path.exists(pidfile):
            os.remove(pidfile)
        if a.keep_hdd and a.hdd:
            import shutil
            time.sleep(1)                       # let the killed process release the image
            shutil.copyfile(run_hdd, a.keep_hdd)
            print(f"hdd: kept this run's HDD as {a.keep_hdd}" +
                  ("" if exited else " (xemu was killed, not closed: check the save loads)"), flush=True)
    atexit.register(cleanup)
    # One directory per run (tools/shots.py: prune, sort, the gallery): run.log, meta.json and the screenshots.
    rundir = os.path.join(OUTDIR, "runs", time.strftime("%Y%m%d_%H%M%S") + "_" + istem)
    os.makedirs(rundir, exist_ok=True)
    log = open(os.path.join(rundir, "run.log"), "w", encoding="utf-8")
    json.dump({"argv": sys.argv, "image": os.path.abspath(image), "xbe": xbe and os.path.abspath(xbe),
               "started": time.strftime("%Y-%m-%d %H:%M:%S")},
              open(os.path.join(rundir, "meta.json"), "w", encoding="utf-8"), indent=1)

    shots = [0]
    last_shot = [None, None]     # (path, content hash) of the last kept screenshot

    def report(line, shot=True):
        shots[0] += 1
        p = screenshot(proc.pid, os.path.join(rundir, f"{shots[0]:02d}.jpg")) if shot else None
        if p:    # black frames are not kept; a frame identical to the previous one points at that one instead
            kind, digest = shots_mod.classify(p)
            if kind == "black" or (digest and digest == last_shot[1]):
                os.remove(p)
                p = None if kind == "black" else last_shot[0]
            else:
                last_shot[:] = [p, digest]
        line = f"[{time.time() - t0:6.1f}s] {line}" + (f"  shot={os.path.relpath(p, ROOT)}" if p else "")
        print(line, flush=True)
        log.write(line + "\n")
        log.flush()

    def dump_post(da):
        """Split a --dump address at its field offset: '*esp+0x4@0xb0' -> ('esp+0x4', 0xb0). Only a trailing
        '@0x<hex>' is the offset, so mangled names ('?g_worldTime@@3MA') pass through whole."""
        m = re.match(r"(.*)@(0x[0-9a-fA-F]+)$", da)
        return (m.group(1), int(m.group(2), 16)) if m else (da, 0)

    def dump_symbol(da):
        """A --dump base: 0xVA or a map symbol (mangled names allowed), optionally +0xN."""
        m = re.match(r"(0x[0-9a-fA-F]+)(?:\+(0x[0-9a-fA-F]+))?$", da)
        if m:
            return int(m.group(1), 16) + int(m.group(2) or "0", 16)
        dofs = 0
        m = re.match(r"(.*)\+(0x[0-9a-fA-F]+)$", da)
        if m and not (syms and da in syms.by_name):          # map-symbol+0xN
            da, dofs = m.group(1), int(m.group(2), 16)
        va = syms.by_name.get(da) if syms else None
        if va is None:
            raise ValueError(f"no map symbol {da!r}")
        return va + dofs

    text = next(((sx["va"], sx["va"] + sx["vsize"]) for sx in Xbe(xbe).sections if sx["name"] == ".text"),
                (0, 0)) if xbe else (0x11000, 0x2CC200)   # plain .xiso: the original game .text

    def backtrace(esp, n=256, keep=20, rng=None):
        """Stack scan: dwords that point into .text (or rng: (lo, hi)), likely return addresses, innermost first."""
        lo, hi = rng or text
        b = g.mem(esp, n * 4) or b""
        out = []
        for i in range(len(b) // 4):
            v = struct.unpack_from("<I", b, 4 * i)[0]
            if lo <= v < hi:
                out.append(f"{v:#x} {where(v)}")
                if len(out) >= keep:
                    break
        return out

    def where(va):
        return syms.lookup(va) if syms else f"{va:#x}"

    nstops = skipped = nullcalls = 0
    mlog, chain, stalled, mdir = None, [], False, None
    M = {"cur": 0, "hits": 0, "deadline": None, "done": False, "stop_at": None,
         "retry_at": None, "retry_keys": [], "retries": 0, "retry_gap": 5.0,
         "cnext": None, "ctries": 0, "cok": False}     # cursor step: next read time, taps so far, read == V once
    bhits, thits = {}, {}
    last_user_hit = None
    last_hshot_hit = None
    tfirst, ccount = {}, {}            # --count-silenced: first-hit time; name -> (counter va, base dword, t)
    silenced = {}                      # --silence-traps: name -> (stub va, hits, pop, eax, write ok)
    t0 = time.time()
    try:
        g = Gdb(a.port)
        g.cmd("?")
        bps = {}
        entry = trap_fn = None
        if syms:
            x = Xbe(xbe)
            entry = x.entry
            if entry != syms.by_name.get("_mainCRTStartup"):
                print(f"warning: XBE entry {entry:#x} != map _mainCRTStartup", flush=True)
            trap_fn = syms.by_name.get("_MvpTrap")
            stub_base = min((syms.by_name[n] for n in traps if n in syms.by_name), default=None)
            for va, what in ((entry, "entry"), (trap_fn, "trap"), (syms.by_name.get("_main"), "main")):
                if va:
                    g.bp(va)
                    bps[va] = what
        pending = {}

        def arm(p):
            for va, w in p.items():
                g.bp(va)
                bps[va] = w
            report(f"armed {len(p)} breakpoints", shot=False)
            p.clear()
        arm_on = None
        if a.arm_after:                         # SPEC[:N] - arm the --break list at the Nth hit of SPEC
            spec, _, n = a.arm_after.partition(":")
            va = int(spec, 16) if spec.startswith("0x") else syms.by_name.get(spec)
            arm_on = (va, int(n or 1))
            g.bp(va)
            bps[va] = "arm:" + spec
        # ---- key anchors (--keys-from / "@SPEC" in --keys / --keys-file) and recording (--record)
        # mvploop10: "@SPEC[:N]" starts a further anchor; the "+T:key" entries after it count from the Nth hit of
        # SPEC after the previous anchor fired (a chain: a lost press stalls the chain instead of landing on the
        # wrong screen). Every anchor breakpoint stays set for the whole run, and hits of one anchor closer than
        # --anchor-debounce to its previous hit are ignored (mvploop11: a second call of the question set-up
        # 0.4 s after the first fired two same-function anchors at once); --record applies the same rules, so
        # its hit counts replay as recorded.
        def resolve(spec):
            """Anchor spec -> key: ('bp', va) or ('screen', value written to g_feCurrentScreen)."""
            if syms:                                # a macro recorded on the original, replayed on our build
                spec = ORIG_ANCHOR_SYMS.get(spec.lower(), spec)
                if spec.lower().startswith(f"screen={ORIG_SCREENMGR:#x}+"):
                    spec = "screen=" + SCREENMGR_SYM + spec[len(f"screen={ORIG_SCREENMGR:#x}"):]
            if spec.startswith("screen="):
                v = spec[7:]
                base, plus, off = v.rpartition("+")
                if not plus:
                    base, off = v, "0"
                bva = int(base, 16) if base.startswith("0x") else (syms.by_name.get(base) if syms else None)
                if bva is None:
                    raise SystemExit(f"anchor {spec}: unknown symbol {base}")
                return ("screen", (bva + int(off, 16)) & 0xFFFFFFFF)
            va = int(spec, 16) if spec.startswith("0x") else (syms.by_name.get(spec) if syms else None)
            if va is None and syms and spec.startswith("?") and "@@" in spec:
                # the decorated name's signature changed (e.g. void -> bool return): match on ?name@scope@@ alone
                stem = spec[:spec.index("@@") + 2]
                hits = [n for n in syms.by_name if n.startswith(stem)]
                if len(hits) == 1:
                    print(f"anchor {spec}: not in the map, using {hits[0]}", flush=True)
                    va = syms.by_name[hits[0]]
            if va is None:
                raise SystemExit(f"anchor {spec}: not in the map")
            return ("bp", va)

        def resolve_mem(spec):
            """Cursor-step memory spec '[screen=]BASE[+0xOFF][@0xFIELD][/SIZE]' -> (va, size). BASE is 0xVA or a map
            symbol; the original's g_screenMgr (0x559390) is translated to our map's, like screen anchors."""
            m = re.match(r"(?:screen=)?(.+?)(?:@(0x[0-9a-fA-F]+))?(?:/([124]))?$", spec)
            base, fld, size = m.group(1), int(m.group(2) or "0", 16), int(m.group(3) or "4")
            if syms and base.lower().startswith(f"{ORIG_SCREENMGR:#x}"):
                base = SCREENMGR_SYM + base[len(f"{ORIG_SCREENMGR:#x}"):]
            if base.endswith("+0x0"):
                base = base[:-4]
            try:
                return (dump_symbol(base) + fld) & 0xFFFFFFFF, size
            except ValueError as e:
                raise SystemExit(f"cursor step {spec}: {e}")

        def parse_key(k, base):
            kt, kn = k.split(":", 1)
            kn, _, hold = kn.partition("*")             # start*1.5: hold for 1.5 s (default 0.3)
            # 2026-10-09: recorded 0.10 s taps were lost when the host was busy (an mvplink compile), but a
            # 0.25 s minimum made a d-pad 'down' count as several presses (wrong menu). Keep the recorded holds
            # (MIN_HOLD 0) and don't compile while a macro runs.
            ht = max(MIN_HOLD, float(hold) if hold else 0.3)
            kt = float(kt) + base
            # mvploop9: re-post the key-down every 0.1 s while held (like keyboard auto-repeat). A press was
            # still lost in some runs: SDL clears its key state when the window loses focus, and a single
            # down message then never reaches XInputGetState.
            return [(kt, kn, False), (kt + ht, kn, True)] + [(kt + i * 0.1, kn, None) for i in range(1, int(ht / 0.1))]

        keyq = []
        chain = []                                  # [{spec, key, n, keys}]
        toks = [k for k in a.keys.split(",") if k]
        if a.keys_file:
            if any(k[0] in "@+" for k in toks) or a.keys_from:
                raise SystemExit("--keys-file: --keys may only add absolute T:key presses (no @/+ or --keys-from)")
            toks += read_keys_file(a.keys_file)
        if a.keys_from:
            toks.insert(0, "@" + a.keys_from)
        for k in toks:
            if k.startswith("@"):
                cs, cn = split_n(k[1:])
                chain.append({"spec": cs, "key": resolve(cs), "n": cn, "keys": []})
            elif k.startswith("~"):                 # mvploop34: a cursor step (see CURSOR_RE, on_anchor)
                m = CURSOR_RE.match(k)
                if not m or m.group(4) not in OPPOSITE_KEY:
                    raise SystemExit(f"bad cursor step {k!r}: want ~[T:]SPEC==VALUE:up|down|left|right[*HOLD]")
                if not chain:
                    raise SystemExit(f"cursor step {k!r} needs an @anchor step before it")
                cva, csz = resolve_mem(m.group(2))
                chain.append({"spec": k[1:].split(":", 1)[1] if m.group(1) else k[1:], "n": 1, "keys": [],
                              "key": ("cursor", cva, csz, int(m.group(3), 0), m.group(4), float(m.group(5) or 0.1),
                                      float(m.group(1)) if m.group(1) else None)})
            elif k.startswith("+"):
                if chain:
                    chain[-1]["keys"].append(k[1:])
                else:
                    print(f"warning: {k} has no anchor before it; ignored", flush=True)
            else:
                keyq += parse_key(k, 0.0)
        keyq.sort(key=lambda e: (e[0], e[2] is True))
        # agent 51: game-time events (docs/research/emulator.md "Game-time events"). WHEN = [race+|stepN+]rS: race step
        # S, the port's `racestep` (1/60 s steps of the world clock g_worldTime 0x60EA20 = g_raceClock.m_time since
        # its last reset, port/platform/testscript.cpp). Events are run at the port script's own point: once per
        # Swap, at the top of the next CB3Game::Update 0x165F0, before any of its simulation steps (and their pad
        # polls) run. The stop is a write watchpoint on g_game.randomB 0x4D1FDC, which Update writes first thing (the
        # per-Swap generator step, the write at 0x16617; other writers of it, the front end's picks, are told apart
        # by their EIP). There the screen shows the frame the port's shot would take and a write lands before the next
        # step. rS-rS1/PER repeats every PER steps up to S1 (--poke-repeat: a pin, written on every Swap as the
        # port's `pin`; --peek: a log line every PER steps). A map build (MVP) has no such fixed point: there the
        # race clock's own writes (once per step) stop the guest instead.
        rev = []                                    # game-time events: dicts (kind, base, n0, n1, per, next, done ..)
        # rS+N: N Swaps after the first Swap that saw race step S (the port's `frames N` after a `wait racestep>=S`;
        # the clock stands still while paused, Swaps go on)
        # stepK+fN: N Swaps after the Swap in which chain step K's anchor fired (the port's `frames N` after its
        # `wait screen=..`), for a screen that comes after the race (a finish card, results)
        RW_RE = re.compile(r"^(?:(race|step(\d+))\+)?(?:r(\d+)(?:\+(\d+))?|f(\d+))(?:-r?(\d+)/(\d+))?$")

        def rwhen(w):
            m = RW_RE.match(w)
            if not m:
                return None
            base = int(m.group(2)) if m.group(2) else m.group(1)
            if m.group(5) is not None:
                if not isinstance(base, int) or m.group(6):
                    raise SystemExit(f"game-time {w!r}: fN needs a stepK+ base and no range")
                return {"base": base, "fn": int(m.group(5)), "n0": -1, "n1": -1, "per": 1, "next": -1, "off": 0,
                        "done": False, "at": None}
            n0 = int(m.group(3))
            return {"base": base, "n0": n0, "off": int(m.group(4) or 0),
                    "n1": int(m.group(6)) if m.group(6) else n0, "per": max(1, int(m.group(7) or 1)), "next": n0,
                    "done": False, "at": None}

        def rmem(rest, opt, p):
            mm = re.match(r"(.+)=(-?(?:0x[0-9a-fA-F]+|\d+))$", rest)
            if not mm:
                raise SystemExit(f"bad {opt} {p!r}: want WHEN:MEM=VALUE")
            va, sz = resolve_mem(mm.group(1))
            return va, sz, int(mm.group(2), 0)
        # --poke-repeat [race+|stepN+]T0-END/swap: written on EVERY Swap (the port's `pin`) from T0 s after the base
        # until END = T1 s after it, or rS = race step S (r0: the clock's reset at the race load). For the front end
        # before a race (no race step yet), e.g. the event-car RNG. (/step: the same.)
        for p in list(a.poke_repeat):
            m = re.match(r"^(?:(race|step(\d+))\+)?([0-9.]+)-(r\d+|[0-9.]+)/(?:swap|step):(.+)$", p)
            if not m:
                continue
            a.poke_repeat.remove(p)
            e = {"kind": "wpin", "base": int(m.group(2)) if m.group(2) else m.group(1), "t0": float(m.group(3)),
                 "end": m.group(4), "done": False, "changed": 0, "writes": 0}
            e["va"], e["sz"], e["val"] = rmem(m.group(5), "--poke-repeat", p)
            rev.append(e)
        for opt, lst, kind in (("--poke", a.poke, "poke"), ("--poke-repeat", a.poke_repeat, "pin")):
            for p in list(lst):
                w, _, rest = p.partition(":")
                e = rwhen(w)
                if e is None:
                    continue
                lst.remove(p)
                e["kind"] = kind
                e["va"], e["sz"], e["val"] = rmem(rest, opt, p)
                e["changed"] = 0
                rev.append(e)
        for p in list(a.peek):
            w, _, rest = p.partition(":")
            e = rwhen(w)
            if e is None:
                continue
            a.peek.remove(p)
            mm = re.match(r"(.+?)(?::(\d+))?$", rest)
            e.update(kind="peek", spec=mm.group(1), cnt=int(mm.group(2) or 4))
            rev.append(e)
        for p in a.snap_at:                         # --snap-at rS[+N]:0xVA:0xLEN:NAME -> NAME.bin in the run directory
            mm = re.match(r"^(.+?):(0x[0-9a-fA-F]+):(0x[0-9a-fA-F]+):([\w.-]+)$", p)
            e = rwhen(mm.group(1)) if mm else None
            if e is None:
                raise SystemExit(f"bad --snap-at {p!r}: want [stepN+]rS[+N]:0xVA:0xLEN:NAME")
            e.update(kind="snap", va=int(mm.group(2), 16), len=int(mm.group(3), 16), name=mm.group(4))
            rev.append(e)
        for srng in list(a.seed_rng):
            w, _, names = srng.partition("=")
            e0 = rwhen(w)
            if e0 is None:
                continue
            a.seed_rng.remove(srng)
            tbl = json.load(open(RNG_STATES_JSON))
            only = set(names.split(",")) if names else None
            for ent in tbl["ours" if syms else "original"]:
                if only is not None and ent["name"] not in only:
                    continue
                rva, _ = resolve_mem(ent["at"])
                for off, val in zip((0, 4), (int(v, 0) for v in tbl["seed"][ent.get("seed", "default")])):
                    rev.append(dict(e0, kind="poke", va=rva + off, sz=4, val=val, changed=0))
        for p in list(a.shot_at):
            # rS[+N]/COUNT/EVERY: COUNT shots EVERY Swaps apart (the port's `shot NAME COUNT EVERY` counts frames)
            m = re.match(r"^((?:(?:race|step\d+)\+)?(?:r\d+(?:\+\d+)?|f\d+))(?:/(\d+)/(\d+))?:([\w.-]+)$", p)
            if not m:
                continue
            a.shot_at.remove(p)
            e = rwhen(m.group(1))
            e.update(kind="shot", cnt=int(m.group(2) or 1), every=int(m.group(3) or 1), taken=0, name=m.group(4))
            rev.append(e)
        rclock = (syms.by_name.get("?g_worldTime@@3MA") if syms else None) or RACE_CLOCK
        rwatch, rwatch_eip = (rclock, None) if syms else (SWAP_WATCH, SWAP_WATCH_EIP)
        RW = {"armed": False, "cur": None, "seen": False, "stops": 0, "step": None}
        # the watch is armed from the earliest base (None: at once; an fN event's step K needs it armed before K)
        rw_bases = [(e["base"] - 1 or None) if e.get("fn") is not None else e["base"] for e in rev]
        rw_first = None if None in rw_bases else min((b for b in rw_bases if isinstance(b, int)), default="race")

        def rw_shots_done():
            return all(e["done"] for e in rev if e["kind"] == "shot")

        def rw_stop():
            """A Swap ended (the original: the top of CB3Game::Update; a map build: a race clock write, where the
            port's race step is the value the PREVIOUS write left). The guest is stopped: run every due event."""
            raw = g.mem(rclock, 4)
            nv = struct.unpack("<f", raw)[0] if raw and len(raw) == 4 else None
            prev = RW["cur"]
            reset = prev is not None and nv is not None and nv < prev
            if reset and not RW["seen"]:
                report(f"race clock reset ({prev:.3f} -> {nv:.3f}): race steps count from here", shot=False)
            swap_mode = rwatch != rclock
            if swap_mode and reset:
                RW["seen"] = True
            cur = nv if swap_mode else prev     # the clock as the port's script would read it now
            RW["stops"] += 1
            now_s = time.time() - t0
            for e in rev:                       # /swap pins: every Swap inside their window
                if e["kind"] != "wpin" or e["done"]:
                    continue
                b = poke_base([e["base"]])
                if b is None or now_s < b + e["t0"]:
                    continue
                if e["end"].startswith("r"):
                    over = RW["seen"] and cur is not None and int(cur * 60.0 + 0.5) >= int(e["end"][1:])
                else:
                    over = now_s > b + float(e["end"])
                if over:
                    e["done"] = True
                    report(f"PIN/swap {e['va']:#x} done after {e['writes']} writes (the game had changed it "
                           f"{e['changed']} times)", shot=False)
                    continue
                new = (e["val"] & ((1 << (8 * e["sz"])) - 1)).to_bytes(e["sz"], "little")
                old = g.mem(e["va"], e["sz"])
                rr = g.cmd(f"M{e['va']:x},{e['sz']:x}:" + new.hex())
                if not e["writes"] or rr != "OK":
                    report(f"PIN/swap {e['va']:#x}/{e['sz']}: {int.from_bytes(old, 'little') if old else '?'} -> "
                           f"{e['val']}{'' if rr == 'OK' else ' WRITE FAILED: ' + str(rr)}", shot=False)
                e["writes"] += 1
                e["changed"] += old != new
            rs = int(cur * 60.0 + 0.5) if RW["seen"] and cur is not None else None
            RW["step"] = rs
            if True:
                for e in rev:
                    if e["done"] or poke_base([e["base"]]) is None:
                        continue
                    k = e["kind"]
                    s = rs
                    if e.get("fn") is not None:
                        # stepK+fN: the end of the N-th Swap after the one in which chain step K's anchor fired (the
                        # port's `frames N` after a `wait screen=..`); no race step needed
                        st = M.get("sstop", {}).get(e["base"])
                        if st is None:
                            continue
                        due = st + 1 + e["fn"] + (e["every"] * e["taken"] if k == "shot" else 0)
                        if RW["stops"] < due:
                            continue
                        s = rs if rs is not None else 0
                    elif s is None:
                        continue
                    elif k in ("poke", "shot", "snap"):
                        # rS+N: the first Swap at race step S starts the count; fire N Swaps later (shots: then
                        # every EVERY Swaps)
                        if e["at"] is None:
                            if s < e["n0"]:
                                continue
                            e["at"] = RW["stops"]
                        due = e["at"] + e["off"] + (e["every"] * e["taken"] if k == "shot" else 0)
                        if RW["stops"] < due:
                            continue
                    if k == "pin" and s > e["n1"]:
                        e["done"] = True
                        report(f"PIN r{e['n0']}-r{e['n1']} {e['va']:#x} done: the game had changed it on "
                               f"{max(0, e['changed'] - 1)} Swaps", shot=False)
                    elif k in ("poke", "pin") and s >= e["next"]:
                        # a pin: every Swap from r(n0) to r(n1) (also while the race clock stands, e.g. paused)
                        new = (e["val"] & ((1 << (8 * e["sz"])) - 1)).to_bytes(e["sz"], "little")
                        old = g.mem(e["va"], e["sz"])
                        rr = g.cmd(f"M{e['va']:x},{e['sz']:x}:" + new.hex())
                        if old != new:
                            e["changed"] += 1
                        if k == "poke" or not e.get("writes") or rr != "OK":
                            report(f"{'POKE' if k == 'poke' else 'PIN'} r{s} {e['va']:#x}/{e['sz']}: "
                                   f"{int.from_bytes(old, 'little') if old else '?'} -> {e['val']}"
                                   f"{'' if rr == 'OK' else ' WRITE FAILED: ' + str(rr)}", shot=False)
                        e["writes"] = e.get("writes", 0) + 1
                        if k == "poke":
                            e["done"] = True
                    elif k == "peek" and s >= e["next"]:
                        try:
                            kbase, kpost = dump_post(e["spec"].lstrip("*"))
                            kaddr = dump_symbol(kbase)
                            if e["spec"].startswith("*"):
                                kaddr = g.dword(kaddr)
                            kaddr += kpost
                            kb = g.mem(kaddr, 4 * e["cnt"]) or b""
                            kv = [struct.unpack_from("<I", kb, 4 * i)[0] if len(kb) >= 4 * i + 4 else None
                                  for i in range(e["cnt"])]
                            report(f"PEEK r{s} {e['spec']} @{kaddr:#x}: " +
                                   " ".join(f"{v:08x}" if v is not None else "????????" for v in kv), shot=False)
                        except Exception as ex:  # noqa: BLE001 - diagnostics only
                            report(f"PEEK r{s} {e['spec']}: {ex}", shot=False)
                        while e["next"] <= s:
                            e["next"] += e["per"]
                        e["done"] = e["next"] > e["n1"]
                    elif k == "snap":
                        blob = g.mem(e["va"], e["len"]) or b""
                        sp = os.path.join(rundir, e["name"] + ".bin")
                        with open(sp, "wb") as f:
                            f.write(blob)
                        e["done"] = True
                        report(f"SNAP r{s} {e['va']:#x}+{e['len']:#x} -> {os.path.relpath(sp, ROOT)} "
                               f"({len(blob):#x} bytes)", shot=False)
                    elif k == "shot":
                        nm = e["name"] if e["cnt"] == 1 else f"{e['name']}.{e['taken']}"
                        time.sleep(RW_SHOT_SETTLE_S)
                        sp = screenshot(proc.pid, os.path.join(rundir, nm + ".png"))
                        e["taken"] += 1
                        e["done"] = e["taken"] >= e["cnt"]
                        report(f"NAMED SHOT {nm} {os.path.relpath(sp, ROOT) if sp else 'FAILED'} (r{s})", shot=False)
            if reset:
                RW["seen"] = True
            RW["cur"] = nv
            if all(e["done"] for e in rev):
                g.cmd(f"z2,{rwatch:x},4")
                RW["armed"] = False
                report(f"game-time events done ({RW['stops']} stops); watch removed", shot=False)
        pokes = []                                  # --poke: [base, T, va, size, value, done]; base None/"race"/step N
        for p in a.poke:
            m = re.match(r"(?:(race|step(\d+))\+)?([0-9.]+):(.+)=(-?(?:0x[0-9a-fA-F]+|\d+))$", p)
            if not m:
                raise SystemExit(f"bad --poke {p!r}: want [race+|stepN+]T:MEM=VALUE")
            pva, psz = resolve_mem(m.group(4))
            pbase = int(m.group(2)) if m.group(2) else m.group(1)
            pokes.append([pbase, float(m.group(3)), pva, psz, int(m.group(5), 0), False])
        for p in a.poke_repeat:                     # agent 31: one --poke every PERIOD s from T0 to T1
            m = re.match(r"(?:(race|step(\d+))\+)?([0-9.]+)-([0-9.]+)/([0-9.]+):(.+)=(-?(?:0x[0-9a-fA-F]+|\d+))$", p)
            if not m or float(m.group(5)) <= 0:
                raise SystemExit(f"bad --poke-repeat {p!r}: want [race+|stepN+]T0-T1/PERIOD:MEM=VALUE")
            pva, psz = resolve_mem(m.group(6))
            pbase = int(m.group(2)) if m.group(2) else m.group(1)
            t, t1, per = float(m.group(3)), float(m.group(4)), float(m.group(5))
            while t <= t1 + 1e-6:
                pokes.append([pbase, t, pva, psz, int(m.group(7), 0), False])
                t += per
        # --seed-rng WHEN: one 4-byte poke per word of every RNG state in tools/rng_states.json (agent_rng)
        for srng in a.seed_rng:
            m = re.match(r"(?:(race|step(\d+))\+)?([0-9.]+)(?:=(.+))?$", srng)
            if not m:
                raise SystemExit(f"bad --seed-rng {srng!r}: want [race+|stepN+]T[=name,name,...]")
            tbl = json.load(open(RNG_STATES_JSON))
            build = "ours" if syms else "original"
            only = set(m.group(4).split(",")) if m.group(4) else None     # =names: just these table rows
            for ent in tbl[build]:
                if only is not None and ent["name"] not in only:
                    continue
                rva, _ = resolve_mem(ent["at"])
                sa, sb = (int(v, 0) for v in tbl["seed"][ent.get("seed", "default")])
                for off, val in ((0, sa), (4, sb)):
                    pokes.append([int(m.group(2)) if m.group(2) else m.group(1), float(m.group(3)), rva + off, 4,
                                  val, False])
            print(f"--seed-rng {srng}: {len(tbl[build]) if only is None else len(only)} RNG states ({build} build)",
                  flush=True)
        # --peek WHEN:[*]ADDR[@0xOFF][:N]: log N dwords at that moment (guest halted), e.g. racer positions at race+30
        peeks = []                                  # [base, T, spec, n, done]
        for p in a.peek:
            m = re.match(r"(?:(race|step(\d+))\+)?([0-9.]+):(.+?)(?::(\d+))?$", p)
            if not m:
                raise SystemExit(f"bad --peek {p!r}: want [race+|stepN+]T:[*]ADDR[@0xOFF][:N]")
            peeks.append([int(m.group(2)) if m.group(2) else m.group(1), float(m.group(3)), m.group(4),
                          int(m.group(5) or 4), False])
        # --shot-at WHEN[/N/EVERY]:NAME (porttest.py): [base, T, name, n, every, taken]
        named_shots = []
        for p in a.shot_at:
            m = re.match(r"(?:(race|step(\d+))\+)?([0-9.]+)(?:/(\d+)/([0-9.]+))?:([\w.-]+)$", p)
            if not m:
                raise SystemExit(f"bad --shot-at {p!r}: want [race+|stepN+]T[/N/EVERY]:NAME")
            named_shots.append([int(m.group(2)) if m.group(2) else m.group(1), float(m.group(3)), m.group(6),
                                int(m.group(4) or 1), float(m.group(5) or 0), 0])
        # --halt-shot WHEN:VA[#N][?MEM<op>VALUE]:NAME (agent 50): [base, T, va, n, cond, name, state, hits]
        # state 0 waiting, 1 armed, 2 taken; cond (mem_va, size, op, value) or None
        halt_shots = []
        cond_re = re.compile(r"(0x[0-9a-fA-F]+)(?:/([124]))?(>=|<=|==|!=|>|<)([-0-9a-fA-Fx.]+f?)$")
        for p in a.halt_shot:
            m = re.match(r"(?:(race|step(\d+))\+)?([0-9.]+):(0x[0-9a-fA-F]+)(?:#(\d+))?(?:\?([^:]+))?:([\w.-]+)$", p)
            conds = []
            for c in (m.group(6).split("&") if m and m.group(6) else []):
                mc = cond_re.match(c)
                if not mc:
                    m = None
                    break
                v = mc.group(4)
                v = struct.unpack("<I", struct.pack("<f", float(v[:-1])))[0] if v.endswith("f") else int(v, 0)
                conds.append((int(mc.group(1), 16), int(mc.group(2) or 4), mc.group(3), v))
            if not m:
                raise SystemExit(f"bad --halt-shot {p!r}: want [race+|stepN+]T:0xVA[#N][?0xMEM[/SIZE]<op>VALUE[&..]]"
                                 ":NAME")
            halt_shots.append([int(m.group(2)) if m.group(2) else m.group(1), float(m.group(3)), int(m.group(4), 16),
                               int(m.group(5) or 1), conds, m.group(7), 0, 0])

        def poke_base(p):
            """Seconds since t0 that a --poke's T counts from, or None while that point isn't reached yet."""
            if p[0] is None:
                return 0.0
            if p[0] == "race":
                return M.get("race_t")
            return M.get("step_t", {}).get(p[0])
        then_keys = [k.lstrip("+") for k in a.macro_then_keys.split(",") if k]
        if chain and a.macro_timeout:
            M["deadline"] = t0 + max(a.macro_first_timeout,
                                     max((e[0] for e in keyq), default=0) + a.macro_timeout)
        anchor_last = {}                            # key -> time of its last counted (debounced) hit
        rec = None
        screen_var = None
        anchor_specs = {}                           # key -> spec (recording)
        if a.record or any(c["key"][0] == "screen" for c in chain):
            screen_var = ORIG_SCREEN_VAR
            if syms:
                fade = syms.by_name.get(SCREEN_VAR_SYM)
                screen_var = syms.by_name.get(OLD_SCREEN_VAR_SYM) or (fade + 0x1F0 if fade else None)
        if a.record:
            for spec in ([] if a.no_default_anchors else
                         [s if syms else f"{o:#x}" for s, o in DEFAULT_ANCHORS]) + a.anchor:
                try:
                    anchor_specs[resolve(spec)] = spec
                except SystemExit as e:
                    print(f"warning: {e}", flush=True)
        for c in chain:
            anchor_specs.setdefault(c["key"], c["spec"])
        for key, spec in anchor_specs.items():
            if key[0] == "bp" and key[1] not in bps:
                g.bp(key[1])
                bps[key[1]] = "anchor:" + spec
        members = screen_members()
        smgr = syms.by_name.get("?g_screenMgr@@3VCScreenMgr@@A") if syms else ORIG_SCREENMGR

        def screen_spec(val):
            """A g_feCurrentScreen value -> (spec, label), symbolic when it points into a map symbol."""
            if smgr and 0 <= val - smgr < 0x10000:
                off = val - smgr
                base = "?g_screenMgr@@3VCScreenMgr@@A" if syms else f"{smgr:#x}"
                return f"screen={base}+{off:#x}", "screen g_screenMgr." + members.get(off, f"+{off:#x}")
            if syms:
                i = bisect.bisect_right(syms.addrs, val) - 1
                if i >= 0 and val - syms.addrs[i] < 0x1000 and not syms.names[i][0].startswith("_f_"):
                    return f"screen={syms.names[i][0]}+{val - syms.addrs[i]:#x}", f"screen {syms.names[i][0]}"
            return f"screen={val:#x}", f"screen {val:#x}"

        def set_screen_watch():
            if screen_var is not None:
                report(f"anchor watch on g_feCurrentScreen {screen_var:#x}: {g.cmd(f'Z2,{screen_var:x},4')!r}",
                       shot=False)

        def arm_halt_shot(h):
            """Set a --halt-shot's breakpoint (the guest must be halted)."""
            if h[2] in bps and bps[h[2]] != "hshot":
                report(f"HALT SHOT {h[5]}: {h[2]:#x} is already a breakpoint ({bps[h[2]]}): not armed", shot=False)
                h[6] = 2
                return
            g.bp(h[2])
            bps[h[2]] = "hshot"
            h[6], h[7] = 1, 0
            report(f"halt shot {h[5]} armed at {h[2]:#x} (hit #{h[3]}"
                   + "".join(f", {c[0]:#x}/{c[1]} {c[2]} {c[3]:#x}" for c in h[4]) + ")", shot=False)

        def on_anchor(key, halted=False):
            now = time.time()
            if now - anchor_last.get(key, -1e9) < a.anchor_debounce:
                return
            anchor_last[key] = now
            if mlog is not None:
                spec, label = screen_spec(key[1]) if key[0] == "screen" else (anchor_specs.get(key, f"{key[1]:#x}"),) * 2
                n = len(mlog.events) + 1
                shot = screenshot(proc.pid, os.path.join(mdir, f"{n:03d}.jpg"))
                shot = os.path.relpath(shot, ROOT).replace("\\", "/") if shot else None
                mlog.event(now, key, spec, label, shot)
                mlog.write(t0, now)
                report(f"anchor #{n}: {label} ({spec})" + (f"  shot={shot}" if shot else ""), shot=False)
            if M["cur"] < len(chain) and chain[M["cur"]]["key"] == key:
                M["hits"] += 1
                M["retry_at"] = None                # the screen moved on: the previous step's press landed
                st = chain[M["cur"]]
                if M["hits"] < st["n"]:
                    return
                base = now - t0
                for k in st["keys"]:
                    keyq.extend(parse_key(k, base))
                keyq.sort(key=lambda e: (e[0], e[2] is True))
                last = max((float(k.split(":")[0]) + float((k.split("*") + ["0.3"])[1]) for k in st["keys"]),
                           default=0.0)
                M["cur"] += 1
                M["hits"] = 0
                M.setdefault("step_t", {})[M["cur"]] = base   # --poke stepN+T counts from here
                if RW["armed"]:                     # stepN+fK game-time events count Swaps from here
                    M.setdefault("sstop", {})[M["cur"]] = RW["stops"]
                if halted:                      # --halt-shot stepN+0 / race+0: armed before the guest resumes
                    for h in halt_shots:
                        if h[6] == 0 and h[1] == 0 and (h[0] == M["cur"] or
                                                        (h[0] == "race" and M["cur"] == len(chain))):
                            arm_halt_shot(h)
                if M["cur"] == len(chain):
                    M["race_t"] = base          # --shots race+START:EVERY counts from here
                report(f"macro step {M['cur']}/{len(chain)}: key clock starts: {st['spec']} hit #{st['n']}",
                       shot=True)
                if a.macro_timeout:
                    M["deadline"] = now + last + a.macro_timeout
                # A confirm press lost under host load leaves the screen where it was, so pressing it again is
                # safe; a lost d-pad press is never resent (a late duplicate would overshoot the menu). In a mixed
                # step (main menu: down, start) only the confirm presses after the last d-pad press are resent.
                names = [k.split(":", 1)[1].split("*")[0] for k in st["keys"]]
                tail = len(names) - next((i for i, n in enumerate(reversed(names)) if n not in RETRY_KEYS), len(names))
                M["retry_keys"], M["retries"] = st["keys"][tail:], 0
                confirm = bool(M["retry_keys"])
                # Into the last anchor the press usually starts a load (car select -> race start: ~6.5 s on both
                # builds, 2026-10-09), and a resent START landing in the race would pause it: wait much longer.
                M["retry_gap"] = MACRO_LAST_RETRY_S if M["cur"] == len(chain) - 1 else MACRO_RETRY_S
                M["retry_at"] = now + last + M["retry_gap"] if confirm and M["cur"] < len(chain) else None
                if M["cur"] < len(chain) and chain[M["cur"]]["key"][0] == "cursor":
                    # mvploop34: the next step is a cursor step; it starts T s after this step fired (default:
                    # 0.3 s after its last key) and needs no resend timer: it reads the menu itself.
                    ct = chain[M["cur"]]["key"][6]
                    M["cnext"], M["ctries"], M["cok"] = now + (ct if ct is not None else last + 0.3), 0, False
                    M["retry_at"] = None
                if M["cur"] == len(chain):
                    M["done"], M["deadline"] = True, None
                    report(f"MACRO DONE at {base:.1f} s ({len(chain)} steps)", shot=False)
                    for spec in a.macro_then_break:
                        va = int(spec, 16) if spec.startswith("0x") else (syms.by_name.get(spec) if syms else None)
                        if va:
                            g.bp(va)
                            bps[va] = "user:" + spec
                    for k in then_keys:
                        keyq.extend(parse_key(k, base))
                    keyq.sort(key=lambda e: (e[0], e[2] is True))
                    if a.macro_then_stop:
                        M["stop_at"] = now + max([last] + [float(k.split(":")[0]) + 1 for k in then_keys]) + 1.0
                else:
                    nxt = chain[M["cur"]]
                    report(f"next key anchor: {nxt['spec']} #{nxt['n']}", shot=False)

        if a.record:
            mdir = os.path.splitext(os.path.abspath(a.record))[0]
            os.makedirs(mdir, exist_ok=True)
            rec = KeyRecorder(proc.pid)
            hdr = [f"# xemu input macro, recorded {time.strftime('%Y-%m-%d %H:%M')} by tools/xemurecord.py",
                   f"# image: {os.path.relpath(os.path.abspath(a.image), ROOT)}",
                   f"# hdd base: {a.hdd or 'toml hdd_path (unpinned)'}",
                   f"# replay: python tools/xemurun.py {a.image} --keys-file {a.record} --skip-traps",
                   "# @ANCHOR:N = the Nth hit after the previous step; +T:key*HOLD = seconds after the anchor"]
            mlog = MacroLog(os.path.abspath(a.record), hdr)
            mlog.write(t0, time.time())
        held = []                               # stop packets that raced a tool interrupt (see halt)

        def halt():
            """Stop the running guest for a tool action (sample, --arm-at). mvploop20: the stop that arrives may be
            a real event that beat the interrupt (a trap stub, breakpoint or watchpoint hit). Round 19 r2 resumed
            such a trap stop as if it were the interrupt, so the guest executed the stub's int3 and died
            (KeBugCheckEx 0x1E). That packet is now queued in `held` for the event handler and None is returned;
            otherwise the registers of the interrupted guest."""
            g.interrupt()
            pkt = g.read_packet(10)
            r = g.regs()
            if bps.get(r["eip"]) is not None or "watch" in str(pkt):
                held.append(pkt)
                return None
            return r

        for spec in a.brk:                      # also for a plain .xiso (no map): hex addresses only
            va = int(spec, 16) if spec.startswith("0x") else (syms.by_name.get(spec) if syms else None)
            if va and (a.arm_at or a.arm_after):
                pending[va] = "user:" + spec
            elif va:
                g.bp(va)
                bps[va] = "user:" + spec
        if not syms:                            # plain .xiso: no entry stop, so set the watchpoints now
            set_screen_watch()
            for w in a.watch:
                report(f"watch {w}: {g.cmd(f'Z2,{int(w, 16):x},4')!r}", shot=False)
        report(f"xemu pid {proc.pid} started; breakpoints: " +
               ", ".join(f"{w}@{v:#x}" for v, w in bps.items()), shot=False)
        last_sample = time.time()
        g.send("c")
        last_eip = None
        # mvploop49: --shots race+START:EVERY starts the timer START s after the macro's last step (the race
        # start), so shots of two builds with different boot times pair up by time after the race start.
        shot_race = bool(a.shots) and a.shots.startswith("race+")
        if shot_race:
            a.shots = a.shots[5:]
        shot_next = float(a.shots.split(":")[0]) if a.shots and not shot_race else None
        while time.time() - t0 < a.timeout and nstops < a.stops:
            if rec:                                 # recording: the pad keys, only while xemu has the focus
                now = time.time()
                downs, ups = rec.poll(now)
                for k, t in ups:
                    mlog.up(k, t)
                for k, t in downs:
                    mlog.down(k, t)
                    log.write(f"[{t - t0:6.1f}s] rec {k} down\n")
                if downs or ups:
                    mlog.write(t0, now)
            if M["deadline"] and time.time() > M["deadline"]:
                st = chain[M["cur"]]
                report(f"MACRO STALLED at step {M['cur'] + 1} (anchor {st['spec']} #{st['n']}; "
                       f"{M['hits']} hits so far)", shot=True)
                stalled = True
                break
            if M["retry_at"] and time.time() > M["retry_at"] and not keyq:
                M["retries"] += 1
                base = time.time() - t0
                for k in M["retry_keys"]:
                    keyq.extend(parse_key("0.0:" + k.split(":", 1)[1], base))
                keyq.sort(key=lambda e: (e[0], e[2] is True))
                report(f"macro step {M['cur']}: next anchor not reached {M['retry_gap']:g} s after the keys; "
                       f"resending {','.join(M['retry_keys'])} (retry {M['retries']}/{MACRO_RETRIES})", shot=False)
                M["retry_at"] = time.time() + M["retry_gap"] + 1 if M["retries"] < MACRO_RETRIES else None
                if M["deadline"]:
                    M["deadline"] += M["retry_gap"] + 1
            if M["stop_at"] and time.time() > M["stop_at"] and not keyq:
                report("macro complete: --macro-then-stop", shot=True)
                break
            if M["cnext"] and time.time() >= M["cnext"] and M["cur"] < len(chain):
                # mvploop34: a cursor step '~SPEC==V:key'. Under host load a d-pad tap is sometimes lost and
                # sometimes counted twice, so the menu's own cursor is read (guest halted for the read, as for
                # --arm-at) and taps are sent until it holds V on two reads CURSOR_SETTLE_S apart.
                cst = chain[M["cur"]]
                _, cva, csz, ctgt, ckey, chold, _ = cst["key"]
                r = halt()
                if r is None:                   # a real event raced the interrupt: the guest is stopped at it and
                    M["cnext"] = time.time() + 0.1      # the handler resumes it next; never halt() it twice
                    continue
                raw = g.mem(cva, csz)
                g.resume(r["eip"], bps)
                val = int.from_bytes(raw, "little") if raw and len(raw) == csz else None
                now = time.time()
                if val == ctgt:
                    if M["cok"]:
                        M["cnext"] = None
                        report(f"macro step {M['cur'] + 1}: {cst['spec']}: read {val} twice", shot=False)
                        on_anchor(cst["key"])
                    else:
                        M["cok"], M["cnext"] = True, now + CURSOR_SETTLE_S
                    continue
                M["cok"] = False
                if M["ctries"] >= CURSOR_TRIES:
                    report(f"MACRO STALLED at step {M['cur'] + 1} (cursor {cst['spec']}: still {val} after "
                           f"{CURSOR_TRIES} taps)", shot=True)
                    stalled = True
                    break
                M["ctries"] += 1
                press = None if val is None else (ckey if val < ctgt else OPPOSITE_KEY[ckey])
                if press:
                    keyq.extend(parse_key(f"0:{press}*{chold}", now - t0))
                    keyq.sort(key=lambda e: (e[0], e[2] is True))
                report(f"macro step {M['cur'] + 1}: cursor {cva:#x}/{csz} = {val}, want {ctgt}: "
                       f"{press or 'unreadable, read again'} (tap {M['ctries']}/{CURSOR_TRIES})", shot=False)
                M["cnext"] = now + (chold if press else 0) + CURSOR_SETTLE_S
                continue
            if rev and not RW["armed"] and not all(e["done"] for e in rev) and \
                    poke_base([rw_first if rw_first is not None else "race"]) is not None:
                # game-time events: the per-Swap write watchpoint, from the earliest event's base step (give the
                # events a base before the race load, so the clock's reset is seen: a race step counts from it)
                r = halt()
                if r is None:
                    continue
                rr = g.cmd(f"Z2,{rwatch:x},4")
                raw = g.mem(rclock, 4)
                RW["cur"] = struct.unpack("<f", raw)[0] if raw and len(raw) == 4 else None
                RW["armed"] = True
                report(f"game-time watch on {rwatch:#x}: {rr!r} (race clock now {RW['cur']}); {len(rev)} events",
                       shot=False)
                g.resume(r["eip"], bps)
                continue
            pdue = next((p for p in pokes if not p[5] and poke_base(p) is not None
                         and time.time() - t0 >= p[1] + poke_base(p)), None)
            if pdue is not None:                # mvploop52: --poke, the guest halted as for a cursor read
                r = halt()
                if r is None:                   # a real event raced the interrupt: handled next, then retried
                    continue
                _, pt, pva, psz, pval, _ = pdue
                old = g.mem(pva, psz)
                new = (pval & ((1 << (8 * psz)) - 1)).to_bytes(psz, "little")
                rr = g.cmd(f"M{pva:x},{psz:x}:" + new.hex())
                ok = rr == "OK" and g.mem(pva, psz) == new
                g.resume(r["eip"], bps)
                pdue[5] = True
                report(f"POKE {pva:#x}/{psz}: {int.from_bytes(old, 'little') if old else '?'} -> {pval}"
                       f"{'' if ok else ' WRITE FAILED: ' + str(rr)}", shot=False)
                continue
            if memw is not None and memw.due():
                # --mem-watch: one stop for all watches. The stall the player feels is interrupt -> continue.
                ts = time.perf_counter()
                memw.next_t = max(memw.next_t + memw.period, time.time())
                r = halt()
                if r is None:                   # a real event raced the interrupt: handled next, sampled after
                    continue
                res = memw.sample(g.mem)
                g.resume(r["eip"], bps)
                memw.record(res, (time.perf_counter() - ts) * 1000)
                continue
            hdue = next((h for h in halt_shots if h[6] == 0 and poke_base(h) is not None
                         and time.time() - t0 >= h[1] + poke_base(h)), None)
            if hdue is not None:                # --halt-shot: arm its breakpoint (the guest halted to set it)
                r = halt()
                if r is None:
                    continue
                arm_halt_shot(hdue)
                g.resume(r["eip"], bps)
                continue
            sdue = next((s for s in named_shots if s[5] < s[3] and poke_base(s) is not None
                         and time.time() - t0 >= s[1] + s[4] * s[5] + poke_base(s)), None)
            if sdue is not None:                # --shot-at: no guest stop (PrintWindow of the window, as --shots)
                nm = sdue[2] if sdue[3] == 1 else f"{sdue[2]}.{sdue[5]}"
                sp = screenshot(proc.pid, os.path.join(rundir, nm + ".png"))
                sdue[5] += 1
                report(f"NAMED SHOT {nm} {os.path.relpath(sp, ROOT) if sp else 'FAILED'}", shot=False)
                if a.stop_after_shots and all(s[5] >= s[3] for s in named_shots) and rw_shots_done() and \
                        all(h[6] == 2 for h in halt_shots):
                    report("all named shots taken: --stop-after-shots", shot=False)
                    break
                continue
            kdue = next((p for p in peeks if not p[4] and poke_base(p) is not None
                         and time.time() - t0 >= p[1] + poke_base(p)), None)
            if kdue is not None:                # --peek: the guest halted as for --poke; log dwords, resume
                r = halt()
                if r is None:
                    continue
                kdue[4] = True
                try:
                    _, kt, kspec, kn, _ = kdue
                    kderef = kspec.startswith("*")
                    kbase, kpost = dump_post(kspec.lstrip("*"))
                    kaddr = dump_symbol(kbase)
                    if kderef:
                        kaddr = g.dword(kaddr)
                    kaddr += kpost
                    kv = [g.dword(kaddr + 4 * i) for i in range(kn)]
                    report(f"PEEK {kspec} @{kaddr:#x} (t={time.time() - t0:.2f}): " +
                           " ".join(f"{v:08x}" if v is not None else "????????" for v in kv), shot=False)
                except Exception as e:  # noqa: BLE001 - diagnostics only
                    report(f"PEEK {kdue[2]}: {e}", shot=False)
                g.resume(r["eip"], bps)
                continue
            while keyq and time.time() - t0 >= keyq[0][0]:
                kt, kn, up = keyq.pop(0)
                send_key(proc.pid, kn, bool(up))
                if up is not None:          # None = a repeat of a held key's down message
                    ts = time.time()
                    report(f"key {kn} {'up' if up else 'down'} (at {kt:g} s)", shot=not up and not a.no_key_shots)
                    late = time.time() - ts
                    if up is False and late > 0.05:
                        # mvploop10: the key-down screenshot (PrintWindow) stalls xemu's UI thread for ~0.5 s;
                        # the down, its repeats and the up were then all handled in one SDL pump and the
                        # guest never saw the press (A presses lost at random). Push this key's pending
                        # up/repeats back by the stall so the hold time survives.
                        keyq = [(t + late, n, u) if n == kn else (t, n, u) for (t, n, u) in keyq]
                        keyq.sort(key=lambda e: (e[0], e[2] is True))
            if shot_race and shot_next is None and M.get("race_t") is not None:
                shot_next = M["race_t"] + float(a.shots.split(":")[0])
            if shot_next is not None and time.time() - t0 >= shot_next:
                shot_next += float(a.shots.split(":")[1])
                rt = f" race+{time.time() - t0 - M['race_t']:.1f}s" if shot_race else ""
                report(f"shot{rt}", shot=True)
            wait = min(a.sample - (time.time() - last_sample), max(0.5, a.timeout - (time.time() - t0)))
            if shot_next is not None:           # wake up for the next timed screenshot too
                wait = min(wait, shot_next - (time.time() - t0))
            if keyq:
                wait = min(wait, keyq[0][0] - (time.time() - t0))
            if pending and a.arm_at:
                wait = min(wait, a.arm_at - (time.time() - t0))
            if M["deadline"]:
                wait = min(wait, M["deadline"] - time.time())
            if M["stop_at"]:
                wait = min(wait, M["stop_at"] - time.time())
            if M["retry_at"]:
                wait = min(wait, M["retry_at"] - time.time())
            if M["cnext"]:
                wait = min(wait, M["cnext"] - time.time())
            for p in pokes:                     # --poke: wake up for the next due write
                if not p[5] and poke_base(p) is not None:
                    wait = min(wait, p[1] + poke_base(p) - (time.time() - t0))
            for p in peeks:
                if not p[4] and poke_base(p) is not None:
                    wait = min(wait, p[1] + poke_base(p) - (time.time() - t0))
            for s in named_shots:
                if s[5] < s[3] and poke_base(s) is not None:
                    wait = min(wait, s[1] + s[4] * s[5] + poke_base(s) - (time.time() - t0))
            for h in halt_shots:
                if h[6] == 0 and poke_base(h) is not None:
                    wait = min(wait, h[1] + poke_base(h) - (time.time() - t0))
            if memw is not None:
                wait = min(wait, memw.wait())
            if rec:
                wait = 0.01                         # key polling rate
            if pending and a.arm_at and time.time() - t0 >= a.arm_at:
                r = halt()                      # the guest is stopped either way: arming is safe here
                arm(pending)
                if r is None:
                    continue                    # a real event raced the interrupt: handled next, which resumes
                g.resume(r["eip"], bps)
                continue
            try:
                pkt = held.pop(0) if held else g.read_packet(timeout=max(0.01 if rec or memw else 0.2, wait))
            except socket.timeout:
                if proc.poll() is not None:
                    report(f"xemu exited rc={proc.returncode}", shot=False)
                    break
                if memw is not None and memw.due():
                    continue                    # woke for a memory-watch sample: taken at the top of the loop
                if time.time() - last_sample < a.sample:
                    continue                    # woke for a screenshot only: the guest keeps running
                last_sample = time.time()
                r = halt()
                if r is None:
                    continue
                stuck = " (same as last sample)" if r["eip"] == last_eip else ""
                last_eip = r["eip"]
                report(f"sample eip={r['eip']:#x} {where(r['eip'])} esp={r['esp']:#x}{stuck}")
                for spec in a.sample_float:     # mvploop21: e.g. the world clock, to measure the guest's speed
                    fa = int(spec, 16) if spec.startswith("0x") else (syms.by_name.get(spec) if syms else None)
                    fv = g.dword(fa) if fa is not None else None
                    report(f"    sample-float {spec} = " +
                           (f"{struct.unpack('<f', struct.pack('<I', fv))[0]:.3f}" if fv is not None else "?"),
                           shot=False)
                if not stuck and not (text[0] <= r["eip"] < text[1]):
                    # outside the game's .text (kernel wait, library section): show who is waiting
                    for line in backtrace(r["esp"], keep=12, rng=(text[0], 0x800000)):
                        report("    bt " + line, shot=False)
                g.resume(r["eip"], bps)
                continue
            r = g.regs()
            eip = r["eip"]
            what = bps.get(eip)
            mw = re.search(r"watch:([0-9a-fA-F]+)", str(pkt))
            if mw and screen_var is not None and int(mw.group(1), 16) == screen_var:
                val = g.dword(screen_var)
                if val is not None:
                    on_anchor(("screen", val), halted=True)
                g.resume(eip, bps)
                continue
            if mw and RW["armed"] and abs(int(mw.group(1), 16) - rwatch) < 16:   # (a wider store reports its start)
                if rwatch_eip is None or eip == rwatch_eip:     # (the front end's picks write it too)
                    rw_stop()
                g.resume(eip, bps)
                if a.stop_after_shots and any(e["kind"] == "shot" for e in rev) and rw_shots_done() and \
                        all(s[5] >= s[3] for s in named_shots) and all(h[6] == 2 for h in halt_shots):
                    report("all named shots taken: --stop-after-shots", shot=False)
                    break
                continue
            if a.watch and "watch" in str(pkt):
                report(f"WATCH {str(pkt)[:40]} eip={eip:#x} {where(eip)} " +
                       " ".join(f"{k}={r[k]:#x}" for k in ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp")),
                       shot=False)
                g.send("c")
                continue
            if what == "entry":
                ke = {} if a.no_kernel_bps else kernel_exports(g)
                idt, txt = ({}, "--no-kernel-bps") if a.no_kernel_bps else idt_handlers(g)
                hot = {va & ~0xFFF: n for va, n in kernel_exports(g, HOT_KERNEL_EXPORTS).items()}
                for va, n in list(ke.items()):
                    if va & ~0xFFF in hot:          # see HOT_KERNEL_EXPORTS
                        report(f"no bp on {n} {va:#x}: shares its page with {hot[va & ~0xFFF]}", shot=False)
                        del ke[va]
                for va, (v, n) in list(idt.items()):
                    if va & ~0xFFF in hot:
                        report(f"no bp on {n} {va:#x}: shares its page with {hot[va & ~0xFFF]}", shot=False)
                        del idt[va]
                for va, n in ke.items():
                    g.bp(va)
                    bps[va] = "kernel:" + n
                for va, (v, n) in idt.items():
                    if v == 0x0E and a.no_pf:
                        continue
                    g.bp(va)
                    bps[va] = "fault:" + n
                set_screen_watch()
                for w in a.watch:                   # write watchpoints (QEMU gdbstub Z2)
                    report(f"watch {w}: {g.cmd(f'Z2,{int(w, 16):x},4')!r}", shot=False)
                report(f"entry reached eip={eip:#x}; kernel bps {sorted(ke.values())}; "
                       f"fault bps {sorted(n for v, n in idt.values())}" +
                       ("" if idt else f"; no IDT from monitor: {txt[:80]!r}"))
                g.resume(eip, bps)
                continue
            if what == "main":
                report(f"_main reached eip={eip:#x}")
                g.resume(eip, bps)
                continue
            if what and what.startswith("anchor:"):
                on_anchor(("bp", eip), halted=True)
                g.resume(eip, bps)
                continue
            if what == "hshot":
                # --halt-shot (agent 50): count the hits of each armed shot at this VA; the one whose hit count and
                # condition hold is captured now, with the guest halted (the window shows the frame presented last)
                if last_hshot_hit == (eip, tuple(sorted(r.items()))):
                    g.resume(eip, bps)      # the stub re-reporting one call (see the user: breakpoints)
                    continue
                last_hshot_hit = (eip, tuple(sorted(r.items())))
                for h in halt_shots:
                    if h[6] != 1 or h[2] != eip:
                        continue
                    h[7] += 1
                    if h[7] < h[3]:
                        continue
                    ok = True
                    for cva, csz, cop, cval in h[4]:
                        raw = g.mem(cva, csz)
                        v = int.from_bytes(raw, "little") if raw and len(raw) == csz else None
                        if v is None or not {">=": v >= cval, "<=": v <= cval, "==": v == cval, "!=": v != cval,
                                             ">": v > cval, "<": v < cval}[cop]:
                            ok = False
                            break
                    if not ok:
                        continue
                    sp = screenshot(proc.pid, os.path.join(rundir, h[5] + ".png"))
                    h[6] = 2
                    report(f"halt shot {h[5]}: hit #{h[7]} at {time.time() - t0:.2f} s", shot=False)
                    report(f"NAMED SHOT {h[5]} {os.path.relpath(sp, ROOT) if sp else 'FAILED'}", shot=False)
                if not any(h[6] == 1 and h[2] == eip for h in halt_shots):
                    g.bp(eip, False)
                    del bps[eip]
                if a.stop_after_shots and all(s[5] >= s[3] for s in named_shots) and rw_shots_done() and \
                        all(h[6] == 2 for h in halt_shots):
                    report("all named shots taken: --stop-after-shots", shot=False)
                    break
                g.resume(eip, bps)
                continue
            if what and what.startswith("arm:"):
                bhits[eip] = bhits.get(eip, 0) + 1
                if bhits[eip] == arm_on[1]:
                    report(f"arm point {what[4:]} hit #{bhits[eip]}", shot=False)
                    arm(pending)
                g.resume(eip, bps)
                continue
            if what and what.startswith("user:"):
                # The same breakpoint again with every register equal is the stub re-reporting one call (a step
                # that took an interrupt; see resume()), not a second call: don't count it.
                if last_user_hit == (eip, tuple(sorted(r.items()))):
                    g.resume(eip, bps)
                    continue
                last_user_hit = (eip, tuple(sorted(r.items())))
                bhits[eip] = bhits.get(eip, 0) + 1
                for spec in a.snapshot if bhits[eip] == 1 else ():
                    sva, sn, spath = spec.split(":", 2)
                    blob = g.mem(int(sva, 16), int(sn, 16)) or b""
                    open(spath, "wb").write(blob)
                    report(f"snapshot {sva}+{sn} -> {spath} ({len(blob):#x} bytes)", shot=False)
                a.snapshot = []
                if bhits[eip] > a.break_log and bhits[eip] % 50:
                    g.resume(eip, bps)
                    continue
                for spec in a.dump:
                    try:
                        da, dn = spec.split(":") if ":" in spec else (spec, "16")
                        deref = da.startswith("*")      # *esp+0xc: the dword there is the address to dump
                        da = da.lstrip("*")
                        post = 0                        # *esp+0x4@0xb0: deref, then add 0xb0 (a field of the object)
                        da, post = dump_post(da)
                        mreg = re.match(r"(e[a-d]x|e[sd]i|e[bs]p)([+-]0x[0-9a-fA-F]+)?$", da)
                        if mreg:                        # register-relative: ebp+0x94
                            da = r[mreg.group(1)] + (int(mreg.group(2), 16) if mreg.group(2) else 0)
                            if deref:
                                da = g.dword(da)
                        else:
                            da = dump_symbol(da)
                            if deref:
                                da = g.dword(da)
                        da += post
                        vals = [g.dword(da + 4 * i) for i in range(int(dn, 0))]
                        report(f"    dump {spec} @{da:#x}: " + " ".join(
                            f"{v:08x}" if v is not None else "????????" for v in vals), shot=False)
                    except Exception as e:  # noqa: BLE001 - diagnostics only
                        report(f"    dump {spec}: {e}", shot=False)
                top = [g.dword(r["esp"] + 4 * i) for i in range(6)]
                report(f"BREAK {what[5:]} #{bhits[eip]} eip={eip:#x} {where(eip)} " +
                       " ".join(f"{k}={r[k]:#x}" for k in ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp")) +
                       " top=" + " ".join(f"{v:08x}" if v is not None else "????????" for v in top), shot=False)
                if a.break_bt:
                    for line in backtrace(r["esp"], keep=a.break_bt):
                        report("    bt " + line, shot=False)
                if a.sample_float and time.time() - last_sample >= a.sample:
                    # per-frame breaks keep the stub busy, so the timed sample never fires: read the floats here
                    last_sample = time.time()
                    for spec in a.sample_float:
                        fa = int(spec, 16) if spec.startswith("0x") else (syms.by_name.get(spec) if syms else None)
                        fv = g.dword(fa) if fa is not None else None
                        report(f"    sample-float {spec} = " +
                               (f"{struct.unpack('<f', struct.pack('<I', fv))[0]:.3f}" if fv is not None else "?"),
                               shot=False)
                g.resume(eip, bps)
                continue
            nstops += 1
            stack = [g.dword(r["esp"] + 4 * i) for i in range(6)]
            sstr = " ".join(f"{v:08x}" if v is not None else "????????" for v in stack)
            if what == "trap":
                ret, namep = stack[0], stack[1]
                name = g.cstr(namep) if namep else None
                tid = (ret - 10 - stub_base) // 16 if ret and stub_base else None
                row = traps.get(name or "", {})
                thits[name] = thits.get(name, 0) + 1
                if thits[name] == 1:
                    tfirst[name] = time.time() - t0
                if thits[name] <= 3 or thits[name] % 100 == 0:
                  report((f"(x{thits[name]}) " if thits[name] > 1 else "") + f"TRAP id={tid} {name} va={row.get('va') or '?'} from={row.get('referenced_from', '?')} "
                       f"caller={stack[2]:#x} {where(stack[2])}", shot=a.trap_shots)
                pop, ctor = trap_return(name or "")
                if a.skip_traps and stack[2] and pop is not None and skipped < a.max_skips:
                    skipped += 1
                    nstops -= 1
                    g.cmd("P8=" + struct.pack("<I", stack[2]).hex())
                    g.cmd("P4=" + struct.pack("<I", r["esp"] + 12 + pop).hex())
                    rv = next((v for k, v in trap_rets if k in (name or "")), None)
                    eax = (stack[3] or 0) if ctor == "hidden" else r["ecx"] if ctor else (rv if rv is not None else 0)
                    g.cmd("P0=" + struct.pack("<I", eax & 0xFFFFFFFF).hex())
                    log.write(f"  skipped (popped {pop}, eax={'this' if ctor else hex(eax)})" + chr(10))
                    if a.silence_traps and thits[name] >= a.silence_traps and name not in silenced and ret:
                        # stub = push str (5); call MvpTrap (5); int3 + pad: 16 bytes. Overwrite its start with the
                        # skip's effect: mov eax,imm32 / mov eax,ecx (ctor), then ret / ret imm16.
                        sva = ret - 10
                        code = (b"\x8B\x44\x24\x04" if ctor == "hidden" else b"\x8B\xC1" if ctor
                                else b"\xB8" + struct.pack("<I", eax & 0xFFFFFFFF)) + \
                               (b"\xC2" + struct.pack("<H", pop) if pop else b"\xC3")
                        if a.count_silenced and namep:
                            # inc dword [namep] (6 bytes) + the return (<= 8 bytes): fits the 16-byte stub
                            ccount[name] = (namep, g.dword(namep), time.time() - t0)
                            code = b"\xFF\x05" + struct.pack("<I", namep) + code
                        rr = g.cmd(f"M{sva:x},{len(code):x}:" + code.hex())
                        ok = rr == "OK" and g.mem(sva, len(code)) == code
                        silenced[name] = (sva, thits[name], pop, "this" if ctor else hex(eax), ok)
                        report(f"SILENCED trap {name} va={row.get('va') or '?'} stub={sva:#x} after {thits[name]} "
                               f"hits (ret {pop}, eax={'this' if ctor else hex(eax)}){'' if ok else ' WRITE FAILED: ' + rr}",
                               shot=False)
                    g.send("c")
                    continue
                report(f"stopped at trap {name} (skipped {skipped}" +
                       (f", --max-skips {a.max_skips} reached)" if skipped >= a.max_skips else ")"))
                break
            if what and what.startswith("fault:"):
                v = next(k for k, (n2) in VECTORS.items() if "fault:" + n2 == what)
                o = 1 if v in ERRCODE else 0
                feip = stack[o]
                nret = g.dword(r["esp"] + 4 * (o + 3))
                if v == 0x0E and feip == 0 and nullcalls < a.skip_null_calls and nret:
                    # a call through a null function pointer (eip=0): return to the caller with eax=0, as if
                    # the callee were an empty cdecl function (the caller pops its own arguments). Logged
                    # without a screenshot for the first 3 and every 100th (they can repeat every frame).
                    nullcalls += 1
                    nstops -= 1
                    g.cmd("P8=" + struct.pack("<I", nret).hex())
                    g.cmd("P4=" + struct.pack("<I", r["esp"] + 4 * (o + 3) + 4).hex())
                    g.cmd("P0=" + struct.pack("<I", 0).hex())
                    if nullcalls <= 3 or nullcalls % 100 == 0:
                        report(f"NULL CALL skipped (#{nullcalls}, --skip-null-calls {a.skip_null_calls}): "
                               f"returning to {nret:#x} {where(nret)}", shot=False)
                    g.send("c")
                    continue
                cr2 = ""
                if v == 0x0E:
                    txt, _ = g.monitor("info registers")
                    m = re.search(r"CR2=([0-9a-fA-F]+)", txt)
                    cr2 = f" cr2={m.group(1)}" if m else ""
                report(f"FAULT {what[6:]} err={stack[0] if o else 0:#x} at eip={feip:#x} {where(feip)}{cr2} "
                       f"stack={sstr}")
                # the faulting context: registers at the handler entry are the faulting code's (except
                # esp, which the CPU moved past the interrupt frame) and the stack above the frame.
                fesp = r["esp"] + 4 * (o + 3)
                top = [g.dword(fesp + 4 * i) for i in range(8)]
                report("    regs " + " ".join(f"{k}={r[k]:#x}" for k in
                                              ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")) +
                       f" esp={fesp:#x} top=" +
                       " ".join(f"{v:08x}" if v is not None else "????????" for v in top), shot=False)
                for spec in a.dump:
                    try:
                        da, dn = spec.split(":") if ":" in spec else (spec, "16")
                        deref = da.startswith("*")      # *esp+0xc: the dword there is the address to dump
                        da = da.lstrip("*")
                        post = 0                        # *esp+0x4@0xb0: deref, then add 0xb0 (a field of the object)
                        da, post = dump_post(da)
                        mreg = re.match(r"(e[a-d]x|e[sd]i|e[bs]p)([+-]0x[0-9a-fA-F]+)?$", da)
                        if mreg:                        # register-relative: ebp+0x94
                            da = r[mreg.group(1)] + (int(mreg.group(2), 16) if mreg.group(2) else 0)
                            if deref:
                                da = g.dword(da)
                        else:
                            da = dump_symbol(da)
                            if deref:
                                da = g.dword(da)
                        da += post
                        vals = [g.dword(da + 4 * i) for i in range(int(dn, 0))]
                        report(f"    dump {spec} @{da:#x}: " + " ".join(
                            f"{v:08x}" if v is not None else "????????" for v in vals), shot=False)
                    except Exception as e:  # noqa: BLE001 - diagnostics only
                        report(f"    dump {spec}: {e}", shot=False)
                for line in backtrace(fesp):
                    report("    bt " + line, shot=False)
                if a.continue_faults:
                    g.resume(eip, bps)
                    continue
                break
            if what and what.startswith("kernel:"):
                report(f"{what[7:]} code={stack[1]:#x} args={sstr} caller={stack[0]:#x} {where(stack[0])}")
                break
            report(f"STOP {pkt} eip={eip:#x} {where(eip)} eax={r['eax']:#x} ecx={r['ecx']:#x} "
                   f"esp={r['esp']:#x} stack={sstr}")
            break
        else:
            report(f"end: timeout/stops reached ({nstops} stops)")
            if a.count_silenced and thits:
                halt()                          # the guest is running here: stop it to read the counters
                rows = []
                for n, h in thits.items():
                    extra, tsil = 0, None
                    if n in ccount:
                        cva, base, tsil = ccount[n]
                        v = g.dword(cva)
                        extra = ((v - base) & 0xFFFFFFFF) if v is not None and base is not None else -1
                    rows.append((h + max(extra, 0), n, tfirst.get(n, 0.0), tsil, extra < 0))
                report(f"trap census ({len(rows)} traps hit; hits = stops + counted after silencing): "
                       "hits first_s silenced_s name va", shot=False)
                for tot, n, tf, ts, bad in sorted(rows, key=lambda r: -r[0]):
                    report(f"    census {tot}{'?' if bad else ''} {tf:.1f} {'-' if ts is None else f'{ts:.1f}'} {n} "
                           f"va={traps.get(n, {}).get('va') or '?'}", shot=False)
            for bva, bn in sorted(bhits.items()):
                report(f"    break hits {bva:#x} {where(bva)}: {bn}", shot=False)
    except KeyboardInterrupt:
        report("stopped by Ctrl-C", shot=False)
        if not a.record:
            raise
    finally:
        cleanup()
        if memw is not None:
            ln = "memwatch: " + memw.close()
            print(ln, flush=True)
            log.write(ln + chr(10))
        if silenced:
            lines = [f"silenced traps ({len(silenced)}; patched into native returns after --silence-traps "
                     f"{a.silence_traps} hits; later hits are not counted):"]
            for n, (sva, nh, pop, ev, ok) in sorted(silenced.items(), key=lambda kv: -thits.get(kv[0], 0)):
                lines.append(f"    {n} va={traps.get(n, {}).get('va') or '?'} stub={sva:#x} ret {pop} eax={ev}"
                             f"{'' if ok else ' (WRITE FAILED)'}")
            for ln in lines:
                print(ln, flush=True)
                log.write(ln + chr(10))
        if mlog is not None:
            for k in list(mlog.open):           # keys still held at the end
                mlog.up(k, time.time())
            mlog.write(t0, time.time())
            print(f"macro: {len(mlog.events)} anchors, {len(mlog.presses)} key presses -> "
                  f"{os.path.relpath(mlog.path, ROOT)} (screenshots in {os.path.relpath(mdir, ROOT)})", flush=True)
        if chain and not M["done"] and not stalled:
            st = chain[M["cur"]]
            print(f"macro incomplete at the end of the run: step {M['cur'] + 1}/{len(chain)} "
                  f"(anchor {st['spec']} #{st['n']})", flush=True)
        log.close()
    return 3 if stalled else 0


def run(argv=None):
    """main(), with xemu closing its GDB connection (its window closed, or killed elsewhere) as a clean end: exit
    code 0 for a recording (closing xemu is how one stops), 4 otherwise."""
    try:
        return main(argv)
    except (ConnectionResetError, ConnectionAbortedError, BrokenPipeError):
        rec = "--record" in (argv if argv is not None else sys.argv[1:])
        print("end: xemu closed the GDB connection" + (" (recording stopped)" if rec else ""), flush=True)
        return 0 if rec else 4


if __name__ == "__main__":
    sys.exit(run())
