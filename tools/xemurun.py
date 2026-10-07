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
import os
import re
import socket
import struct
import subprocess
import sys
import time
import zlib

sys.path.insert(0, os.path.dirname(__file__))
from xbe import Xbe  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
XEMU_DIR = "C:/Tools/xemu"
XEMU = os.path.join(XEMU_DIR, "xemu.exe")
PIDFILE = os.path.join(ROOT, "build", "xemurun", "xemu.pid")
OUTDIR = os.path.join(ROOT, "build", "xemurun")
KERNEL_BASE = 0x80010000
KERNEL_EXPORTS = {95: "KeBugCheck", 96: "KeBugCheckEx", 49: "HalReturnToFirmware"}
VECTORS = {0x00: "#DE", 0x06: "#UD", 0x0D: "#GP", 0x0E: "#PF"}
ERRCODE = {0x0D, 0x0E}


# ---------------------------------------------------------------- process control (always kill what we started)
def kill_tree(pid):
    subprocess.run(["taskkill", "/PID", str(pid), "/T", "/F"], capture_output=True)


def kill_leftover():
    if os.path.exists(PIDFILE):
        try:
            kill_tree(int(open(PIDFILE).read().strip()))
        except ValueError:
            pass
        os.remove(PIDFILE)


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
        return (prev[k] if k < len(prev) else None), i + 1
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
        k = s.find("@@", i)
        if k < 0:
            return None, len(s)
        return (4 if c == "W" else None), k + 2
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
            _ORIG = Xbe(os.path.join(ROOT, "orig", "default.xbe"))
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
        if rest[i] == "@":                  # ctor/dtor: no return type
            i += 1
        else:
            if rest[i] == "?":
                i += 2
            _, i = _type(rest, i, [])       # return type
        prev, total, inreg = [], 0, 0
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
        """Continue; a breakpoint at EIP is lifted for one single step first (the stub would re-hit it)."""
        if eip in bps:
            self.bp(eip, False)
            self.send("s")
            self.read_packet(30)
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
        "right": (0x27, 0x4D), "back": (0x08, 0x0E)}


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
            # reset its key state); bring xemu's window to the front first (best effort, no wait).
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
def kernel_exports(gdb):
    hdr = gdb.mem(KERNEL_BASE, 0x400)
    if not hdr or hdr[:2] != b"MZ":
        return {}
    pe = struct.unpack_from("<I", hdr, 0x3C)[0]
    exp_rva = struct.unpack_from("<I", hdr, pe + 0x78)[0]
    ed = gdb.mem(KERNEL_BASE + exp_rva, 40)
    base, nfun, _, funcs = struct.unpack_from("<IIII", ed, 16)
    tab = gdb.mem(KERNEL_BASE + funcs, nfun * 4)
    out = {}
    for ordn, name in KERNEL_EXPORTS.items():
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


# ---------------------------------------------------------------- main loop
def main():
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
    ap.add_argument("--continue-faults", action="store_true", help="report faults but keep running")
    ap.add_argument("--skip-traps", action="store_true",
                    help="at a trap, return 0 to the caller (cdecl-style: only safe for no-argument callers)")
    ap.add_argument("--max-skips", type=int, default=100000)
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
    ap.add_argument("--trap-ret", action="append", default=[],
                    help="with --skip-traps: <name-substring>=<value> returns this EAX from matching skipped traps "
                         "(e.g. a polled step function that must report done to get past it)")
    ap.add_argument("--keys", default="",
                    help="T:KEY[*HOLD][,...] - press a pad button at T seconds (held HOLD s, default 0.15) (KEY: start a b x y up down left right "
                         "back); binds the keyboard to port 1")
    ap.add_argument("--dump", action="append", default=[],
                    help="at a fault, dump memory: <0xVA|map-symbol>[:dwords] (repeatable)")
    a = ap.parse_args()
    trap_rets = [(t.split("=", 1)[0], int(t.split("=", 1)[1], 0)) for t in a.trap_ret]

    os.makedirs(OUTDIR, exist_ok=True)
    image, xbe = a.image, None
    if image.lower().endswith(".xbe"):
        xbe = image
        import xisopatch
        image = xisopatch.patch(xbe, "C:/Tools/b3.xiso", a.xiso)
    syms = Symbols(a.map, a.exe, xbe) if xbe else None
    traps = load_traps(a.traps) if xbe else {}

    toml = open(os.path.join(XEMU_DIR, "xemu.toml"), encoding="utf-8").read()
    toml = re.sub(r"(?m)^dvd_path\s*=.*$", f"dvd_path = '{os.path.abspath(image)}'".replace("\\", "/"), toml)
    if a.keys and "[input.bindings]" not in toml:
        toml += "\n[input.bindings]\nport1 = 'keyboard'\n"
    cfg = os.path.join(XEMU_DIR, "xemu_run.toml")
    open(cfg, "w", encoding="utf-8").write(toml)

    kill_leftover()
    kill_all_xemu()        # a second instance would fight over the GDB port and the HDD image
    proc = subprocess.Popen([XEMU, "-config_path", cfg, "-gdb", f"tcp::{a.port}", "-S"], cwd=XEMU_DIR,
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    open(PIDFILE, "w").write(str(proc.pid))

    def cleanup():
        kill_tree(proc.pid)
        if os.path.exists(PIDFILE):
            os.remove(PIDFILE)
    atexit.register(cleanup)
    stem = time.strftime("%H%M%S")
    log = open(os.path.join(OUTDIR, f"run_{stem}.log"), "w", encoding="utf-8")

    shots = [0]

    def report(line, shot=True):
        shots[0] += 1
        p = screenshot(proc.pid, os.path.join(OUTDIR, f"{stem}_{shots[0]:02d}.png")) if shot else None
        line = f"[{time.time() - t0:6.1f}s] {line}" + (f"  shot={os.path.relpath(p, ROOT)}" if p else "")
        print(line, flush=True)
        log.write(line + "\n")
        log.flush()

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

    nstops = skipped = 0
    bhits, thits = {}, {}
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
        keys_on, kbase, relq = None, 0.0, []
        if a.keys_from:                         # SPEC[:N] - start the key clock at the Nth hit of SPEC
            spec, _, n = a.keys_from.partition(":")
            va = int(spec, 16) if spec.startswith("0x") else syms.by_name.get(spec)
            keys_on, kbase = (va, int(n or 1)), None
            g.bp(va)
            bps[va] = "keys:" + spec
        for spec in a.brk:                      # also for a plain .xiso (no map): hex addresses only
            va = int(spec, 16) if spec.startswith("0x") else (syms.by_name.get(spec) if syms else None)
            if va and (a.arm_at or a.arm_after):
                pending[va] = "user:" + spec
            elif va:
                g.bp(va)
                bps[va] = "user:" + spec
        if not syms:                            # plain .xiso: no entry stop, so set the watchpoints now
            for w in a.watch:
                report(f"watch {w}: {g.cmd(f'Z2,{int(w, 16):x},4')!r}", shot=False)
        report(f"xemu pid {proc.pid} started; breakpoints: " +
               ", ".join(f"{w}@{v:#x}" for v, w in bps.items()), shot=False)
        last_sample = time.time()
        g.send("c")
        last_eip = None
        shot_next = float(a.shots.split(":")[0]) if a.shots else None
        keyq = []
        relq = []                                   # "+T:key" entries: T counts from the --keys-from hit
        # mvploop10: "@SPEC[:N]" in --keys starts a further anchor; the "+T:key" entries after it count from
        # the Nth hit of SPEC, and its breakpoint is set only when the previous anchor fires (a chain).
        chain = []                                  # [(spec, n, [keys])] after the first anchor
        anchor_armed = {}                           # va -> time a same-VA chained anchor was armed
        for k in (k for k in a.keys.split(",") if k):
            if k.startswith("@"):
                cs, _, cn = k[1:].partition(":")
                chain.append((cs, int(cn or 1), []))
                continue
            if k.startswith("+"):
                (chain[-1][2] if chain else relq).append(k[1:])
                continue
            kt, kn = float(k.split(":")[0]), k.split(":")[1]
            kn, _, hold = kn.partition("*")             # start*1.5: hold for 1.5 s (default 0.3)
            ht = float(hold) if hold else 0.3
            keyq += [(kt, kn, False), (kt + ht, kn, True)]
            # mvploop9: re-post the key-down every 0.1 s while held (like keyboard auto-repeat). A press was
            # still lost in some runs: SDL clears its key state when the window loses focus, and a single
            # down message then never reaches XInputGetState.
            keyq += [(kt + i * 0.1, kn, None) for i in range(1, int(ht / 0.1))]
        keyq.sort(key=lambda e: (e[0], e[2] is True))
        while time.time() - t0 < a.timeout and nstops < a.stops:
            while keyq and time.time() - t0 >= keyq[0][0]:
                kt, kn, up = keyq.pop(0)
                send_key(proc.pid, kn, bool(up))
                if up is not None:          # None = a repeat of a held key's down message
                    ts = time.time()
                    report(f"key {kn} {'up' if up else 'down'} (at {kt:g} s)", shot=not up)
                    late = time.time() - ts
                    if up is False and late > 0.05:
                        # mvploop10: the key-down screenshot (PrintWindow) stalls xemu's UI thread for ~0.5 s;
                        # the down, its repeats and the up were then all handled in one SDL pump and the
                        # guest never saw the press (A presses lost at random). Push this key's pending
                        # up/repeats back by the stall so the hold time survives.
                        keyq = [(t + late, n, u) if n == kn else (t, n, u) for (t, n, u) in keyq]
                        keyq.sort(key=lambda e: (e[0], e[2] is True))
            if shot_next is not None and time.time() - t0 >= shot_next:
                shot_next += float(a.shots.split(":")[1])
                report("shot", shot=True)
            wait = min(a.sample - (time.time() - last_sample), max(0.5, a.timeout - (time.time() - t0)))
            if shot_next is not None:           # wake up for the next timed screenshot too
                wait = min(wait, shot_next - (time.time() - t0))
            if keyq:
                wait = min(wait, keyq[0][0] - (time.time() - t0))
            if pending and a.arm_at:
                wait = min(wait, a.arm_at - (time.time() - t0))
            if pending and a.arm_at and time.time() - t0 >= a.arm_at:
                g.interrupt()
                g.read_packet(10)
                r = g.regs()
                arm(pending)
                g.resume(r["eip"], bps)
                continue
            try:
                pkt = g.read_packet(timeout=max(0.2, wait))
            except socket.timeout:
                if proc.poll() is not None:
                    report(f"xemu exited rc={proc.returncode}", shot=False)
                    break
                if time.time() - last_sample < a.sample:
                    continue                    # woke for a screenshot only: the guest keeps running
                last_sample = time.time()
                g.interrupt()
                g.read_packet(10)
                r = g.regs()
                stuck = " (same as last sample)" if r["eip"] == last_eip else ""
                last_eip = r["eip"]
                report(f"sample eip={r['eip']:#x} {where(r['eip'])} esp={r['esp']:#x}{stuck}")
                if not stuck and not (text[0] <= r["eip"] < text[1]):
                    # outside the game's .text (kernel wait, library section): show who is waiting
                    for line in backtrace(r["esp"], keep=12, rng=(text[0], 0x800000)):
                        report("    bt " + line, shot=False)
                g.resume(r["eip"], bps)
                continue
            r = g.regs()
            eip = r["eip"]
            what = bps.get(eip)
            if a.watch and "watch" in str(pkt):
                report(f"WATCH {str(pkt)[:40]} eip={eip:#x} {where(eip)} " +
                       " ".join(f"{k}={r[k]:#x}" for k in ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp")),
                       shot=False)
                g.send("c")
                continue
            if what == "entry":
                ke = kernel_exports(g)
                for va, n in ke.items():
                    g.bp(va)
                    bps[va] = "kernel:" + n
                idt, txt = idt_handlers(g)
                for va, (v, n) in idt.items():
                    if v == 0x0E and a.no_pf:
                        continue
                    g.bp(va)
                    bps[va] = "fault:" + n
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
            if what and what.startswith("keys:"):
                # mvploop11: a chained anchor on the same function as the previous one ignores hits in the
                # first second after it was armed (a second call of the same set-up, seen in one run 0.4 s
                # after the first, fired both anchors at once and answered two questions together).
                if anchor_armed.get(eip) and time.time() - anchor_armed[eip] < 1.0:
                    g.resume(eip, bps)
                    continue
                bhits[eip] = bhits.get(eip, 0) + 1
                if bhits[eip] == keys_on[1]:
                    kbase = time.time() - t0
                    report(f"key clock starts: {what[5:]} hit #{bhits[eip]}", shot=True)
                    for k in relq:
                        kt, kn = float(k.split(":")[0]) + kbase, k.split(":")[1]
                        kn, _, hold = kn.partition("*")
                        ht = float(hold) if hold else 0.3
                        keyq += [(kt, kn, False), (kt + ht, kn, True)]
                        keyq += [(kt + i * 0.1, kn, None) for i in range(1, int(ht / 0.1))]
                    keyq.sort(key=lambda e: (e[0], e[2] is True))
                    g.bp(eip, False)
                    del bps[eip]
                    if chain:                   # arm the next anchor of the chain
                        cs, cn, relq = chain.pop(0)
                        nva = int(cs, 16) if cs.startswith("0x") else syms.by_name.get(cs)
                        keys_on = (nva, cn)
                        bhits.pop(nva, None)
                        if nva == eip:
                            anchor_armed[nva] = time.time()
                        g.bp(nva)
                        bps[nva] = "keys:" + cs
                        report(f"next key anchor: {cs} #{cn} at {nva:#x}", shot=False)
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
                        mreg = re.match(r"(e[a-d]x|e[sd]i|e[bs]p)([+-]0x[0-9a-fA-F]+)?$", da)
                        if mreg:                        # register-relative: ebp+0x94
                            da = r[mreg.group(1)] + (int(mreg.group(2), 16) if mreg.group(2) else 0)
                            if deref:
                                da = g.dword(da)
                        else:
                            dofs = 0
                            if "+" in da and not da.startswith("0x"):     # map-symbol+0xN
                                da, dofs = da.rsplit("+", 1)[0], int(da.rsplit("+", 1)[1], 16)
                            da = (int(da, 16) if da.startswith("0x") else (syms.by_name.get(da) if syms else None)) + dofs
                            if deref:
                                da = g.dword(da)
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
                    eax = r["ecx"] if ctor else (rv if rv is not None else 0)
                    g.cmd("P0=" + struct.pack("<I", eax & 0xFFFFFFFF).hex())
                    log.write(f"  skipped (popped {pop}, eax={'this' if ctor else hex(eax)})" + chr(10))
                    g.send("c")
                    continue
                report(f"stopped at trap {name} (skipped {skipped}" +
                       (f", --max-skips {a.max_skips} reached)" if skipped >= a.max_skips else ")"))
                break
            if what and what.startswith("fault:"):
                v = next(k for k, (n2) in VECTORS.items() if "fault:" + n2 == what)
                o = 1 if v in ERRCODE else 0
                feip = stack[o]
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
                        mreg = re.match(r"(e[a-d]x|e[sd]i|e[bs]p)([+-]0x[0-9a-fA-F]+)?$", da)
                        if mreg:                        # register-relative: ebp+0x94
                            da = r[mreg.group(1)] + (int(mreg.group(2), 16) if mreg.group(2) else 0)
                            if deref:
                                da = g.dword(da)
                        else:
                            dofs = 0
                            if "+" in da and not da.startswith("0x"):     # map-symbol+0xN
                                da, dofs = da.rsplit("+", 1)[0], int(da.rsplit("+", 1)[1], 16)
                            da = (int(da, 16) if da.startswith("0x") else (syms.by_name.get(da) if syms else None)) + dofs
                            if deref:
                                da = g.dword(da)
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
            for bva, bn in sorted(bhits.items()):
                report(f"    break hits {bva:#x} {where(bva)}: {bn}", shot=False)
    finally:
        cleanup()
        log.close()


if __name__ == "__main__":
    main()
