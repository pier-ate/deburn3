"""(q20x) What Link.Exe 7.10.3077's /OPT:ICF works on: runs a link under the debug API (tools/c2dbg.py) and records, when the folding starts
(0x448f3a), for every section group the list of its COMDAT sections in the linker's own order: object, section number, relocations, size, flags.

    MSYS_NO_PATHCONV=1 python tools/linkicf.py LINK.rsp OUT.tsv [link options ..]     # the response file and options of a finished link

Writes OUT.tsv, no image. Columns: group, index, object, section number, number of relocations (hex), size, flags (0x2000 = referenced), and
the index behind the sort. The linker sorts each group's list with msvcr71's qsort by (relocations, size) and keeps the FIRST referenced
section of a set of equal ones (0x449da0), so which copy stays, and where it stands in the image, follows from the number and order of ALL
COMDAT sections of the group, the ones /OPT:REF drops included (docs/research/final-link.md "q20x"). `order(rows)` repeats that sort;
`pads()` (q27x) finds the number of unreferenced COMDATs with which the known choices are the game's (finallink.py calls it)."""
import ctypes as C
import os
import struct
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import c2dbg  # noqa: E402
import xdk  # noqa: E402

ICF, BUCKETS, COUNT, LINKER_MOD = 0x448F3A, 0x4B6FA8, 0x4B6FAC, 0x4AB3BC
OPTS = ["/nologo", "/MACHINE:I386", "/SUBSYSTEM:XBOX", "/NODEFAULTLIB", "/LTCG", "/OPT:REF", "/FIXED:NO", "/OPT:ICF"]


class LinkDebugger(c2dbg.Debugger):
    """c2dbg's debugger with breakpoints in Link.Exe itself (image base 0x400000, never moved)"""

    def run(s, bps, stop_after=None):
        k, si, pi = c2dbg.k, c2dbg.StartupInfo(), c2dbg.ProcessInfo()
        si.cb = C.sizeof(si)
        s.c2, s.orig, s.bps = c2dbg.BASE, {}, dict(bps)         # c2dbg adds c2 - BASE: addresses as they are
        e = "\0".join(f"{a}={b}" for a, b in s.env.items()) + "\0\0"
        if not k.CreateProcessW(None, C.create_unicode_buffer(subprocess.list2cmdline(s.cmd)), None, None, False,
                                0x2 | 0x400 | 0x08000000, C.create_unicode_buffer(e), None, C.byref(si), C.byref(pi)):
            raise OSError(C.get_last_error())
        s.h, s.done, t0, ev, step = pi.p, False, time.time(), c2dbg.Event(), {}
        try:
            while True:
                if s.done or time.time() - t0 > s.limit:
                    k.TerminateProcess(s.h, 9)
                    if time.time() - t0 > s.limit + 10:
                        raise TimeoutError("linkicf: time limit")
                if not k.WaitForDebugEvent(C.byref(ev), 5000):
                    continue
                st, u = 0x00010002, bytes(ev.u)
                if ev.code in (2, 3):
                    s.threads[ev.tid] = k.OpenThread(0x1FFFFF, False, ev.tid)
                    if ev.code == 3:
                        for v, f in bps.items():
                            s.addbp(v, f)
                elif ev.code == 4:
                    s.threads.pop(ev.tid, None)
                elif ev.code == 5:
                    s.rc = struct.unpack_from("<I", u, 0)[0]
                    k.ContinueDebugEvent(ev.pid, ev.tid, st)
                    return s.rc
                elif ev.code == 1:
                    code = struct.unpack_from("<I", u, 0)[0]
                    if code in (0x4000001F, 0x80000003):
                        c = s.ctx(ev.tid)
                        a = c.Eip - 1
                        if a in s.orig:
                            c.Eip, s.tid = a, ev.tid
                            s.setctx(ev.tid, c)
                            s.bps[a](s, c)
                            if a in s.orig:
                                s.wr(a, s.orig[a])
                                step[ev.tid] = a
                                c = s.ctx(ev.tid)
                                c.EFlags |= 0x100
                                s.setctx(ev.tid, c)
                    elif code in (0x4000001E, 0x80000004):
                        a = step.pop(ev.tid, None)
                        if a in s.orig:
                            s.wr(a, b"\xcc")
                    else:
                        st = 0x80010001
                k.ContinueDebugEvent(ev.pid, ev.tid, st)
        finally:
            k.CloseHandle(pi.p)
            k.CloseHandle(pi.t)


def text_at(d, a):
    b = d.rd(a, 520) if a > 0x10000 else b""
    if len(b) > 4 and b[1] == 0 and 32 <= b[0] < 127:
        return b.decode("utf-16le", "replace").split("\0")[0]
    s = b.split(b"\0")[0]
    return s.decode("latin-1") if len(s) > 2 and all(32 <= c < 127 for c in s) else ""


def dump(d, _c=None):
    """[(group name, [(object, section number, relocations, size, flags)])]"""
    linker, names, out = d.u32(LINKER_MOD), {}, []

    def mod_name(m):
        if m not in names:
            t = [text_at(d, struct.unpack_from("<I", raw, o)[0]) for raw in [d.rd(m, 0x80)] for o in range(0, len(raw) - 3, 4)]
            lib = next((x for x in t if x.lower().endswith(".lib")), "")
            obj = next((x for x in t if x.lower().endswith((".obj", ".o"))), "") or next((x for x in t if x and x != lib), "")
            b = lambda p: os.path.basename(p.replace("\\", "/"))        # noqa: E731
            names[m] = f"{b(lib)}({b(obj)})" if lib else b(obj)
        return names[m]
    arr = d.u32(BUCKETS)
    for i in range(d.u32(COUNT)):
        b = d.u32(arr + 4 * i)
        grp, data, n = d.u32(b), d.u32(b + 4), d.u32(b + 8)
        raw, rows = d.rd(data, 4 * n), []
        for j in range(n):
            it = struct.unpack_from("<I", raw, 4 * j)[0]
            ct = d.u32(it + 0x20) if it else 0
            if not ct:
                rows.append(("", 0, 0, 0, 0))
                continue
            q = struct.unpack("<15I", d.rd(ct, 60))
            m = q[6]
            sec = 0
            if m:
                a, cnt = d.u32(m + 0x54), d.u32(m + 0x78)
                if a <= ct <= a + cnt * 0x3C:
                    sec = (ct - a) // 0x3C + 1
            rows.append((mod_name(m) if m else "", sec, 0 if m == linker else q[9], q[2] - q[5], q[1]))
        g = d.rd(grp, 0x80)
        nm = next((t for t in (text_at(d, struct.unpack_from("<I", g, o)[0]) for o in range(0, len(g) - 3, 4)) if t), f"{grp:#x}")
        out.append((nm, rows))
    return out


def crt_qsort(a, comp):
    """msvcr71!qsort 0x7c36695f, in place (median of three, selection sort up to 8 elements; not stable)"""
    if len(a) < 2:
        return
    lo, hi, stk = 0, len(a) - 1, []

    def sw(i, j):
        a[i], a[j] = a[j], a[i]
    while True:
        go = False
        if hi - lo + 1 <= 8:
            for h in range(hi, lo, -1):
                mx = lo
                for p in range(lo + 1, h + 1):
                    if comp(a[p], a[mx]) > 0:
                        mx = p
                sw(mx, h)
        else:
            mid = lo + (hi - lo + 1) // 2
            for i, j in ((lo, mid), (lo, hi), (mid, hi)):
                if comp(a[i], a[j]) > 0:
                    sw(i, j)
            l, h = lo, hi                                # noqa: E741
            while True:
                if mid > l:
                    l += 1                               # noqa: E741
                    while l < mid and comp(a[l], a[mid]) <= 0:
                        l += 1                           # noqa: E741
                if mid <= l:
                    l += 1                               # noqa: E741
                    while l <= hi and comp(a[l], a[mid]) <= 0:
                        l += 1                           # noqa: E741
                h -= 1
                while h > mid and comp(a[h], a[mid]) > 0:
                    h -= 1
                if h < l:
                    break
                sw(l, h)
                if mid == h:
                    mid = l
            h += 1
            if mid < h:
                h -= 1
                while h > mid and comp(a[h], a[mid]) == 0:
                    h -= 1
            if mid >= h:
                h -= 1
                while h > lo and comp(a[h], a[mid]) == 0:
                    h -= 1
            if h - lo >= hi - l:
                if lo < h:
                    stk.append((lo, h))
                if l < hi:
                    lo, go = l, True
            else:
                if l < hi:
                    stk.append((l, hi))
                if lo < h:
                    hi, go = h, True
        if go:
            continue
        if not stk:
            return
        lo, hi = stk.pop()


def order(rows):
    """the indices of a group's rows (number of relocations and size in columns 2 and 3) as the linker's comparison 0x4490f0 sorts them"""
    s = lambda d: (d & 0xFFFFFFFF) - ((d & 0x80000000) << 1)        # noqa: E731
    a = list(range(len(rows)))
    crt_qsort(a, lambda x, y: s(rows[x][2] - rows[y][2]) or s(rows[x][3] - rows[y][3]))
    return a


# (q27x) the choices of the .text group the game's addresses show: the kept copy, then its equals ((object, section number); the EA SDK's
# section number depends on our source, so the caller gives it)
CHOICES = [("BuddyRosterName 0x211310", ("buddyapi.obj", None), [("fadesc.obj", 23)]),
           ("~DLBufferList 0x24FC8C", ("networkqueue.obj", 29), [("fpinit.obj", 6), ("voicechatmode.obj", 77), ("voicechatmode.obj", 141)]),
           # our matherr.obj is loaded behind validate.obj, at 0x24D2D7: this choice alone does not bring it to the game's place
           ("__matherr 0x24B2C3",("matherr.obj", 5), [("voicechatmode.obj", 138), ("voicechatmode.obj", 150), ("inactivemode.obj", 106)]),
           ("CallEncoderWithStack 0x251036", ("voiceencoder.obj", 16), [("voicedecoder.obj", 16)])]


def pads(res, sections, limit=120):
    """(q27x) (number, wrong choices): with how many unreferenced COMDATs of one byte in the first object (finallink.py's textpad.obj) the sort keeps
    the game's copy in all of CHOICES, or in most. sections = {"buddyapi.obj": section number of _BuddyRosterName}. 1.5 s per ten numbers."""
    t = [r for g, rows in res if g == ".text" for r in rows if not (r[0] == "textpad.obj" and r[1] > 1)]
    at = {(r[0], r[1]): i for i, r in enumerate(t)}
    want = [(n, at[w[0], w[1] or sections[w[0]]], [at[q] for q in o if q in at]) for n, w, o in CHOICES]
    best = None
    for k in range(limit):
        place = {i - k: p for p, i in enumerate(order([("", 0, 0, 1, 0)] * k + t))}
        wrong = [n for n, w, o in want if any(place[q] < place[w] for q in o)]
        if best is None or len(wrong) < len(best[1]):
            best = k, wrong
        if not wrong:
            break
    return best


def lists(rsp, out, opts):
    """dump() of a real link, stopped where the folding starts (about 4 minutes, most of it code generation)"""
    res = []

    def at_icf(d, c):
        res.extend(dump(d))
        d.done = True
    d = LinkDebugger([xdk.TOOLS["link"], *opts, f"/OUT:{out}", f"@{rsp}"], xdk.env(), limit=900)
    d.run({ICF: at_icf})
    if os.path.exists(out):
        os.remove(out)                      # half an image
    return res


def main():
    rsp, tsv, opts = sys.argv[1], sys.argv[2], sys.argv[3:]
    res = lists(rsp, tsv + ".exe", opts or OPTS)
    with open(tsv, "w") as f:
        for g, rows in res:
            place = {j: i for i, j in enumerate(order(rows))}
            for j, r in enumerate(rows):
                f.write(f"{g}\t{j}\t{r[0]}\t{r[1]}\t{r[2]:08x}\t{r[3]:#x}\t{r[4]:08x}\t{place[j]}\n")
    print({g: len(r) for g, r in res})


if __name__ == "__main__":
    main()
