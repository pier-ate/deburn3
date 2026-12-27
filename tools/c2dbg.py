"""(s1x, from m20r's scratch debugger) Trace the compiler back end: runs the 32-bit XDK Link.Exe under the Win32 debug API
from 64-bit Python and calls Python functions at breakpoints inside C2.Dll (13.10.3077). Library, used by tools/slotorder.py.

    d = c2dbg.Debugger(cmd, xdk.env(), limit=100)
    d.run({0x10788642: fn}, watch=[(address, fn)])        # fn(d, ctx); addresses of C2.Dll for its base 0x10700000
    d.u32(a) d.i32(a) d.rd(a, n) d.cstr(a) d.addbp(va) d.delbp(va) d.trace(ctx)

The process is one we start; C2.Dll on disk is never changed. malloc / new of C2.Dll are replaced by a bump allocator at a
fixed address, so every address of a run is the same in the next run (that is what makes `watch` useful). A run ends at the
latest after `limit` seconds."""
import ctypes as C
import os
import struct
import subprocess
import sys
import time
from ctypes import wintypes as W

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import xdk  # noqa: E402

BASE = 0x10700000
HEAP = 0x60000000
C2DLL = os.path.join(xdk.VC71, "C2.Dll")
IAT = ((0x10866154, 0x200), (0x1086607C, 0x100), (0x1086611C, 0x100), (0x108660E4, 0x180), (0x1086605C, 0x180))
TEXT_END = 0x166000


def same_name(want, name):
    """is `name`, a decorated name read from the compiler, the function `want`? C names (_f) are compared as a whole, or a trace of _f would
    take _fReal when that is compiled first (rwaK); of C++ names any part will do"""
    if want.startswith("_"):
        return name == want or name.startswith(want + "@")
    return want in name


class StartupInfo(C.Structure):
    _fields_ = [("cb", W.DWORD), ("a", W.LPWSTR), ("b", W.LPWSTR), ("c", W.LPWSTR), ("d", W.DWORD * 8), ("w", W.WORD),
                ("r", W.WORD), ("p", C.c_void_p), ("i", W.HANDLE), ("o", W.HANDLE), ("e", W.HANDLE)]


class ProcessInfo(C.Structure):
    _fields_ = [("p", W.HANDLE), ("t", W.HANDLE), ("pid", W.DWORD), ("tid", W.DWORD)]


class Event(C.Structure):
    _fields_ = [("code", W.DWORD), ("pid", W.DWORD), ("tid", W.DWORD), ("pad", W.DWORD), ("u", C.c_ubyte * 160)]


class Context(C.Structure):
    _fields_ = [("Flags", W.DWORD), ("Dr", W.DWORD * 6), ("fl", C.c_ubyte * 112), ("SegGs", W.DWORD), ("SegFs", W.DWORD),
                ("SegEs", W.DWORD), ("SegDs", W.DWORD), ("Edi", W.DWORD), ("Esi", W.DWORD), ("Ebx", W.DWORD),
                ("Edx", W.DWORD), ("Ecx", W.DWORD), ("Eax", W.DWORD), ("Ebp", W.DWORD), ("Eip", W.DWORD),
                ("SegCs", W.DWORD), ("EFlags", W.DWORD), ("Esp", W.DWORD), ("SegSs", W.DWORD), ("ext", C.c_ubyte * 512)]


k = C.WinDLL("kernel32", use_last_error=True)
SZ = C.POINTER(C.c_size_t)
k.ReadProcessMemory.argtypes = [W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, SZ]
k.WriteProcessMemory.argtypes = [W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, SZ]
k.VirtualProtectEx.argtypes = [W.HANDLE, C.c_void_p, C.c_size_t, W.DWORD, C.POINTER(W.DWORD)]
k.VirtualAllocEx.restype = C.c_void_p
k.VirtualAllocEx.argtypes = [W.HANDLE, C.c_void_p, C.c_size_t, W.DWORD, W.DWORD]
k.Wow64GetThreadContext.argtypes = k.Wow64SetThreadContext.argtypes = [W.HANDLE, C.POINTER(Context)]
k.OpenThread.restype = W.HANDLE
k.FlushInstructionCache.argtypes = [W.HANDLE, C.c_void_p, C.c_size_t]
k.GetFinalPathNameByHandleW.argtypes = [W.HANDLE, W.LPWSTR, W.DWORD, W.DWORD]


def entry_point():
    with open(C2DLL, "rb") as f:
        h = f.read(0x400)
    return BASE + struct.unpack_from("<I", h, struct.unpack_from("<I", h, 0x3C)[0] + 40)[0]


class Debugger:
    def __init__(s, cmd, env, limit=60):
        s.cmd, s.env, s.limit = cmd, env, limit
        s.c2, s.h, s.rc, s.tid = None, None, None, None
        s.threads, s.orig, s.bps, s.watch = {}, {}, {}, []

    # memory
    def rd(s, a, n):
        b, g = C.create_string_buffer(n), C.c_size_t()
        k.ReadProcessMemory(s.h, a, b, n, C.byref(g))
        return b.raw[:g.value]

    def u32(s, a):
        r = s.rd(a, 4)
        return struct.unpack("<I", r)[0] if len(r) == 4 else 0

    def i32(s, a):
        v = s.u32(a)
        return v - (1 << 32) if v >> 31 else v

    def g32(s, va):
        """a dword of C2.Dll's own data, by its address for base 0x10700000"""
        return s.u32(va - BASE + s.c2)

    def cstr(s, a, n=400):
        return s.rd(a, n).split(b"\0")[0].decode("latin1") if a > 0x1000 else ""

    def wr(s, a, b):
        if not k.WriteProcessMemory(s.h, a, b, len(b), None):
            o = W.DWORD()
            k.VirtualProtectEx(s.h, a, len(b), 0x40, C.byref(o))
            if not k.WriteProcessMemory(s.h, a, b, len(b), None):
                raise OSError(hex(a))
        k.FlushInstructionCache(s.h, a, len(b))

    # threads, breakpoints
    def ctx(s, tid):
        c = Context()
        c.Flags = 0x1001F
        if not k.Wow64GetThreadContext(s.threads[tid], C.byref(c)):
            raise OSError(C.get_last_error())
        return c

    def setctx(s, tid, c):
        c.Flags = 0x10017
        k.Wow64SetThreadContext(s.threads[tid], C.byref(c))

    def addbp(s, va, fn=None):
        if fn:
            s.bps[va] = fn
        a = va - BASE + s.c2
        if a not in s.orig:
            s.orig[a] = s.rd(a, 1)
            s.wr(a, b"\xcc")

    def delbp(s, va):
        a = va - BASE + s.c2
        if a in s.orig:
            s.wr(a, s.orig.pop(a))

    def _setwatch(s, tid):
        c = s.ctx(tid)
        c.Dr[4], d7 = 0, 0
        for i, (a, _) in enumerate(s.watch[:4]):
            c.Dr[i] = a
            d7 |= 1 << (2 * i) | (0xD << (16 + 4 * i))
        c.Dr[5] = d7
        s.setctx(tid, c)

    def trace(s, c, n=10):
        """return addresses inside C2.Dll found on the stack (heuristic: a call stands in front)"""
        st, out = s.rd(c.Esp, 0x1000), []
        for i in range(0, len(st) - 3, 4):
            v = struct.unpack_from("<I", st, i)[0]
            if s.c2 and s.c2 + 0x1000 < v < s.c2 + TEXT_END:
                p = s.rd(v - 6, 6)
                if len(p) == 6 and (p[1] == 0xE8 or p[0] == 0xFF and p[1] in (0x15, 0x90, 0x91, 0x92, 0x93, 0x96, 0x97)
                                    or p[4] == 0xFF or p[3] == 0xFF):
                    out.append(v - s.c2 + BASE)
                    if len(out) >= n:
                        break
        return out

    def _start(s, entry, bps):
        def fixheap(d, _):
            a = k.VirtualAllocEx(s.h, HEAP, 0x10000000, 0x3000, 0x40)
            if a != HEAP:
                raise OSError("bump heap: %d" % C.get_last_error())
            h = struct.pack("<I", HEAP)
            tail = b"\x83\xc1\x0f\x83\xe1\xf0\x03\xc8\x89\x0d" + h      # add ecx,15; and ecx,-16; add ecx,eax; mov [HEAP],ecx
            s.wr(HEAP, struct.pack("<I", HEAP + 0x1000))
            s.wr(HEAP + 0x100, b"\xa1" + h + b"\x8b\x4c\x24\x04" + tail + b"\xc3")
            s.wr(HEAP + 0x180, b"\xc3")
            s.wr(HEAP + 0x200, b"\xa1" + h + b"\x8b\x4c\x24\x08" + tail + b"\xc2\x08\x00")
            for iat, t in IAT:
                s.wr(iat - BASE + s.c2, struct.pack("<I", HEAP + t))
            s.delbp(entry)
            for v, f in bps.items():
                s.addbp(v, f)
            if s.watch:
                s._setwatch(s.tid)
        return fixheap

    def run(s, bps, watch=()):
        entry = entry_point()
        s.watch, s.orig = list(watch), {}
        s.bps = {entry: s._start(entry, dict(bps))}
        si, pi = StartupInfo(), ProcessInfo()
        si.cb = C.sizeof(si)
        e = "\0".join(f"{a}={b}" for a, b in s.env.items()) + "\0\0"
        if not k.CreateProcessW(None, C.create_unicode_buffer(subprocess.list2cmdline(s.cmd)), None, None, False,
                                0x2 | 0x400 | 0x08000000, C.create_unicode_buffer(e), None, C.byref(si), C.byref(pi)):
            raise OSError(C.get_last_error())
        s.h, t0, ev, step = pi.p, time.time(), Event(), {}
        try:
            while True:
                if time.time() - t0 > s.limit:
                    k.TerminateProcess(s.h, 9)
                    if time.time() - t0 > s.limit + 10:
                        raise TimeoutError("c2dbg: time limit")
                if not k.WaitForDebugEvent(C.byref(ev), 5000):
                    continue
                st, u = 0x00010002, bytes(ev.u)
                q = lambda o: struct.unpack_from("<Q", u, o)[0]  # noqa: E731
                if ev.code in (2, 3):                       # thread / process created
                    s.threads[ev.tid] = k.OpenThread(0x1FFFFF, False, ev.tid)
                elif ev.code == 4:
                    s.threads.pop(ev.tid, None)
                elif ev.code == 5:
                    s.rc = struct.unpack_from("<I", u, 0)[0]
                    k.ContinueDebugEvent(ev.pid, ev.tid, st)
                    if s.rc == 9:
                        raise TimeoutError("c2dbg: time limit")
                    return s.rc
                elif ev.code == 6:                          # DLL loaded
                    b = C.create_unicode_buffer(600)
                    k.GetFinalPathNameByHandleW(q(0), b, 600, 0)
                    k.CloseHandle(W.HANDLE(q(0)))
                    if b.value.lower().endswith("c2.dll"):
                        s.c2 = q(8)
                        s.addbp(entry)
                elif ev.code == 7 and s.c2 and q(0) == s.c2:
                    s.c2, s.orig = None, {}
                elif ev.code == 1:
                    code = struct.unpack_from("<I", u, 0)[0]
                    if code in (0x4000001F, 0x80000003):    # breakpoint
                        c = s.ctx(ev.tid)
                        a = c.Eip - 1
                        if a in s.orig:
                            c.Eip = a
                            s.tid = ev.tid
                            s.setctx(ev.tid, c)
                            s.bps[a - s.c2 + BASE](s, c)
                            if a in s.orig:
                                s.wr(a, s.orig[a])
                                step[ev.tid] = a
                                c = s.ctx(ev.tid)
                                c.EFlags |= 0x100
                                s.setctx(ev.tid, c)
                    elif code in (0x4000001E, 0x80000004):  # single step / data breakpoint
                        c = s.ctx(ev.tid)
                        s.tid, d6 = ev.tid, c.Dr[4]
                        a = step.pop(ev.tid, None)
                        if a in s.orig:
                            s.wr(a, b"\xcc")
                        for i, (_, fn) in enumerate(s.watch[:4]):
                            if d6 & (1 << i) and fn:
                                fn(s, c)
                        c = s.ctx(ev.tid)
                        c.Dr[4] = 0
                        s.setctx(ev.tid, c)
                    else:
                        st = 0x80010001
                k.ContinueDebugEvent(ev.pid, ev.tid, st)
        finally:
            k.CloseHandle(pi.p)
            k.CloseHandle(pi.t)
