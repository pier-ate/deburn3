"""(q20x) What Link.Exe 7.10.3077's /OPT:ICF works on: runs a link under the debug API (tools/c2dbg.py) and records, when the folding starts
(0x448f3a), for every section group the list of its COMDAT sections in the linker's own order: object, section number, relocations, size, flags.

    MSYS_NO_PATHCONV=1 python tools/linkicf.py LINK.rsp OUT.tsv [link options ..]     # the response file and options of a finished link

Writes OUT.tsv, no image. Columns: group, index, object, section number, number of relocations (hex), size, flags (0x2000 = referenced), the
index behind the sort, and the contents' checksum (LTCG writes one too, so equal functions of ours and of the libraries show). The linker sorts
each group's list with msvcr71's qsort by (relocations, size) and keeps the FIRST referenced section of a set of equal ones (0x449da0), so which
copy stays, and where it stands in the image, follows from the number and order of ALL COMDAT sections of the group, the ones /OPT:REF drops
included (docs/research/final-link.md "q20x"). `order(rows)` repeats that sort; `pads()` (q27x, q29x) finds the unreferenced COMDATs with which
the known choices are the game's (finallink.py calls it)."""
import collections
import concurrent.futures
import ctypes as C
import os
import random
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


def object_names(texts):
    """(q29x) {module: name of its object file} from {module: [text or "" per field]}: the field that holds an object name in the most modules decides;
    another field can hold a stale text (networkqueue.obj went by the name of race__placement.obj)"""
    votes = collections.Counter(i for t in texts.values() for i, x in enumerate(t) if x.lower().endswith((".obj", ".o")))
    fields = [i for i, _n in votes.most_common()]
    b = lambda p: os.path.basename(p.replace("\\", "/"))                # noqa: E731
    out = {}
    for m, t in texts.items():
        lib = next((x for x in t if x.lower().endswith(".lib")), "")
        obj = next((t[i] for i in fields if i < len(t) and t[i].lower().endswith((".obj", ".o"))), "") or next((x for x in t if x and x != lib), "")
        out[m] = f"{b(lib)}({b(obj)})" if lib else b(obj)
    return out


def dump(d, _c=None):
    """[(group name, [(object, section number, relocations, size, flags, checksum)])]"""
    linker, texts, out = d.u32(LINKER_MOD), {}, []

    def mod_name(m):                        # the module itself for now: its name follows when all are known
        if m not in texts:
            texts[m] = [text_at(d, struct.unpack_from("<I", raw, o)[0]) for raw in [d.rd(m, 0x80)] for o in range(0, len(raw) - 3, 4)]
        return m
    arr = d.u32(BUCKETS)
    for i in range(d.u32(COUNT)):
        b = d.u32(arr + 4 * i)
        grp, data, n = d.u32(b), d.u32(b + 4), d.u32(b + 8)
        raw, rows = d.rd(data, 4 * n), []
        for j in range(n):
            it = struct.unpack_from("<I", raw, 4 * j)[0]
            ct = d.u32(it + 0x20) if it else 0
            if not ct:
                rows.append(("", 0, 0, 0, 0, 0))
                continue
            q = struct.unpack("<15I", d.rd(ct, 60))
            m = q[6]
            sec = 0
            if m:
                a, cnt = d.u32(m + 0x54), d.u32(m + 0x78)
                if a <= ct <= a + cnt * 0x3C:
                    sec = (ct - a) // 0x3C + 1
            rows.append((mod_name(m) if m else "", sec, 0 if m == linker else q[9], q[2] - q[5], q[1], q[11]))      # (q29x) q[11]: the checksum
        g = d.rd(grp, 0x80)
        nm = next((t for t in (text_at(d, struct.unpack_from("<I", g, o)[0]) for o in range(0, len(g) - 3, 4)) if t), f"{grp:#x}")
        out.append((nm, rows))
    names = object_names(texts)
    return [(nm, [(names.get(r[0], ""), *r[1:]) for r in rows]) for nm, rows in out]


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
    return sort_keys([(r[2] << 32) + r[3] for r in rows])


def sort_keys(k):
    """(q29x) crt_qsort() on a list of numbers (left sorted), with the comparisons written out: the order of the indices, five times as fast"""
    n, a, stk = len(k), list(range(len(k))), []
    if n < 2:
        return a
    lo, hi = 0, n - 1
    while True:
        if hi - lo < 8:
            for h in range(hi, lo, -1):
                mx = lo
                for p in range(lo + 1, h + 1):
                    if k[p] > k[mx]:
                        mx = p
                k[mx], k[h], a[mx], a[h] = k[h], k[mx], a[h], a[mx]
        else:
            mid = lo + (hi - lo + 1) // 2
            for i, j in ((lo, mid), (lo, hi), (mid, hi)):
                if k[i] > k[j]:
                    k[i], k[j], a[i], a[j] = k[j], k[i], a[j], a[i]
            l, h, m = lo, hi, k[mid]                     # noqa: E741  (the value at mid stays the same: mid follows it)
            while True:
                if mid > l:
                    l += 1                               # noqa: E741
                    while l < mid and k[l] <= m:
                        l += 1                           # noqa: E741
                if mid <= l:
                    l += 1                               # noqa: E741
                    while l <= hi and k[l] <= m:
                        l += 1                           # noqa: E741
                h -= 1
                while h > mid and k[h] > m:
                    h -= 1
                if h < l:
                    break
                k[l], k[h], a[l], a[h] = k[h], k[l], a[h], a[l]
                if mid == h:
                    mid = l
            h += 1
            if mid < h:
                h -= 1
                while h > mid and k[h] == m:
                    h -= 1
            if mid >= h:
                h -= 1
                while h > lo and k[h] == m:
                    h -= 1
            if h - lo >= hi - l:
                if lo < h:
                    stk.append((lo, h))
                if l < hi:
                    lo = l
                    continue
            else:
                if l < hi:
                    stk.append((l, hi))
                if lo < h:
                    hi = h
                    continue
        if not stk:
            return a
        lo, hi = stk.pop()


def _in(obj, *secs):
    return [(obj, s) for s in secs]


# (q27x, q29x) every set of equal COMDATs of the library groups of which the game's addresses show the kept copy: (group, name and address, the copies
# that give the game's place, the others). (object, section number); the EA SDK's section number depends on our source, so the caller gives it (None).
# Two or more copies on the left: they stand next to each other in their file, either gives the same image. "*": all sections of the object;
# EQUAL: all other referenced sections with the same size, flags and checksum, which are ours: LTCG's have no object name of their own
EQUAL = "="
CHOICES = [(".text", "_f_001e8760 0x1E8760", _in("code_1e8760.obj", "*"), EQUAL),            # RenderWare's `return 1`, `return 4`: finallink.folded_functions()
           (".text", "_f_001f30d0 0x1F30D0", _in("code_1f30d0.obj", "*"), EQUAL),
           (".text", "_XapipCalculateContentSignatureUpdate@12 0x1CF79D", _in("xcalcsig.obj", 28), _in("xcalcsig.obj", 19)),
           (".text", "_BuddyRosterName 0x211310", _in("buddyapi.obj", None), _in("fadesc.obj", 23)),
           (".text", "??1DLBufferList@XHVNamespace@@QAE@XZ 0x24FC8C", _in("networkqueue.obj", 29), _in("fpinit.obj", 6) + _in("voicechatmode.obj", 77, 141)),
           (".text", "__matherr 0x24B2C3", _in("matherr.obj", 5), _in("voicechatmode.obj", 150) + _in("inactivemode.obj", 106)),
           (".text", "?SetPlaybackPriority@CBaseMode@XHVNamespace@@UAEJU_XUID@@KK@Z 0x24E3AE", _in("voicechatmode.obj", 165), _in("voicechatmode.obj", 144, 156)),
           (".text", "?SetMaxPlaybackStreamsCount@CBaseMode@XHVNamespace@@UAEJK@Z 0x24E3B6", _in("voicechatmode.obj", 168), _in("voicechatmode.obj", 147)),
           (".text", "?VoiceMailPlay@CBaseMode@XHVNamespace@@UAEJPAVCLocalTalker@2@KPBEH@Z 0x24E3BE", _in("voicechatmode.obj", 171, 174), _in("voicechatmode.obj", 159)),
           (".text", "?VoiceMailStop@CBaseMode@XHVNamespace@@UAEJPAVCLocalTalker@2@H@Z 0x24E3C6", _in("voicechatmode.obj", 177), _in("voicechatmode.obj", 135, 162)),
           (".text", "?CallEncoderWithStack@XHVNamespace@@YGHPAXP6AH0PAUNCI_CODEC_IO_BLOCK@@PAUtagVoicePropertiesBlock@@@ZPAUtagNciCodecBlock@@12@Z 0x251036",
            _in("voiceencoder.obj", 16), _in("voicedecoder.obj", 16)),
           ("XONLINE", "?xrldlDelayedConnectHandler@CXo@@IAEJPAUXRL_ASYNC@@@Z 0x3250DD", _in("download.obj", 8), _in("upload.obj", 8)),
           ("XONLINE", "?DownloadCleanupThrottleSettings@CXo@@IAEXPAUXRL_ASYNC@@@Z 0x32515F", _in("download.obj", 20), _in("upload.obj", 23)),
           ("XONLINE", "?xrlulsResponseHeaders@CXo@@IAEJPAX@Z 0x325B53", _in("upload.obj", 32), _in("download.obj", 29)),
           ("XONLINE", "?ASN1Dec_KERB_ENCRYPTION_KEY@@YGHPAUASN1decoding_s@@KPAUKERB_ENCRYPTION_KEY@@@Z 0x326C43", _in("krb5.obj", 26), _in("krb5.obj", 17, 50)),
           ("XONLINE", "?ASN1Enc_KERB_CHECKSUM@@YGHPAUASN1encoding_s@@KPAUKERB_CHECKSUM@@@Z 0x328635", _in("krb5.obj", 134, 137), _in("krb5.obj", 101, 107, 110, 113)),
           ("XONLINE", "?ASN1Dec_PKERB_HOST_ADDRESSES@@YGHPAUASN1decoding_s@@KPAPAUPKERB_HOST_ADDRESSES_s@@@Z 0x326CFF", _in("krb5.obj", 29), _in("krb5.obj", 38)),
           ("XONLINE", "?ASN1Enc_PKERB_HOST_ADDRESSES@@YGHPAUASN1encoding_s@@KPAPAUPKERB_HOST_ADDRESSES_s@@@Z 0x3283FA", _in("krb5.obj", 116, 119), _in("krb5.obj", 125)),
           ("XONLINE", "?SendRecvClose@CXo@@IAEXPAUXONLINETASK_HANDLE__@@@Z 0x32CDBF", _in("baseio.obj", 28), _in("baseio.obj", 22)),
           ("XNET", "??0CArpEntry@CXnEnet@@QAE@XZ 0x339435", _in("xnet.obj", 237), _in("xnet.obj", 224)),
           # the game's .XTLID table names htonl, htons, ntohl and ntohs: all four are referenced
           ("XNET", "_htons@4 0x33A271", _in("sock.obj", 331), _in("sock.obj", 55, 337)),
           ("XNET", "_ntohl@4 0x33A280", _in("sock.obj", 334), _in("sock.obj", 49, 328))]
FILLERS = (0x400, 0x1A)                     # sizes of the second kind of unreferenced COMDAT
SIZES = (0x400, 0x1A, 0x10, 0x18, 0x30, 0x60, 0xC0, 0x200, 0x1000, 8, 7, 3, 0x28)      # (q38x) .. when a third kind is needed


def pads(res, sections, limit=40, seconds=300, first=None):
    """(q27x, q29x; steers only) ({group: [(number, size), ..]}, wrong choices): the unreferenced COMDATs in the first object (finallink.py's textpad.obj)
    with which the sort keeps the game's copy in all of CHOICES: k of one byte, and where no k alone does it, m of another size behind them. The fewest
    first. sections = {"buddyapi.obj": section number of _BuddyRosterName}. 0.02 s per try in .text; after `seconds` the best so far. A copy that no
    longer is in the list, or is not referenced, does not count. first = {group: [(number, size), ..]} of an earlier link, tried before anything else."""
    out, bad, t0 = {}, [], time.time()
    for group in dict.fromkeys(c[0] for c in CHOICES):
        # textpad.obj's own rows are counted anew, but for its .text$ya part (no COMDAT, first section)
        t = [r for g, rows in res if g == group for r in rows if not (r[0] == "textpad.obj" and (r[1] > 1 or group != ".text"))]
        at = {(r[0], r[1]): i for i, r in enumerate(t)}
        want = []
        for g, name, win, others in CHOICES:
            if g == group:
                w = [i for o, s in win for i in ([at[o, s or sections[o]]] if s != "*" and (o, s or sections[o]) in at else
                                                 [i for i, r in enumerate(t) if r[0] == o and r[3] and r[2] == 0] if s == "*" else [])]
                if others == EQUAL:                                                                                                     # (q29x)
                    o = [i for i, r in enumerate(t) if w and r[2:6] == t[w[0]][2:6] and i not in w and (r[4] & 0x2000 or not r[4])]
                else:
                    o = [at[q] for q in others if q in at and (t[at[q]][4] & 0x2000 or not t[at[q]][4])]
                if w and o:
                    want.append((name, w, o))
        keys, best, t1 = [(r[2] << 32) + r[3] for r in t], None, time.time()
        if want and first and first.get(group):
            kinds = [tuple(q) for q in first[group]]
            wrong = wrong_choices(keys, want, kinds)
            if not wrong:
                out[group] = kinds
                continue
        for k, m, size in sorted(((k, m, s) for m in range(limit) for s in (FILLERS if m else (1,)) for k in range(limit * 8 if not m else limit)),
                                 key=lambda q: (q[1] > 0, q[0] + q[1], q)):
            if time.time() - t1 > min(10, seconds / 5) and best:         # it seldom does in .text; the search below does, on many processors
                break
            wrong = wrong_choices(keys, want, [(k, 1), (m, size)])
            if best is None or len(wrong) < len(best[1]):
                best = [q for q in ((k, 1), (m, size)) if q[0]], wrong
            if not wrong or not want:
                break
        # (q38x) two kinds are not always enough (11 choices in .text; none of 48 x 48 in ten sizes): three kinds at random, WORKERS searches at once
        # (link i57: one search next to other work on the computer found none in its time, and everything behind 0x1E8760 stood 0x10 low)
        if best[1]:
            with concurrent.futures.ProcessPoolExecutor(WORKERS) as ex:
                # `seconds` in all, in short turns: when one finds it, the others still finish theirs
                left = {ex.submit(at_random, keys, want, seed, seconds / 40) for seed in range(38, 38 + 40 * WORKERS)}
                while left and best[1]:
                    done, left = concurrent.futures.wait(left, return_when=concurrent.futures.FIRST_COMPLETED)
                    best = min([best, *(f.result() for f in done if f.result())], key=lambda q: len(q[1]))
                for f in left:
                    f.cancel()
        out[group] = best[0]
        bad += best[1]
    return out, bad


WORKERS = max(2, min(16, (os.cpu_count() or 4) - 6))       # nothing else of a build runs at the same time; some 30 MB each


def wrong_choices(keys, want, kinds):
    """the names of the CHOICES that go wrong with unreferenced COMDATs kinds = [(number, size), ..] in front of the list `keys` (sort_keys())"""
    n = sum(q[0] for q in kinds)
    place = [0] * (n + len(keys))
    for p, i in enumerate(sort_keys([size for m, size in kinds for _ in range(m)] + keys)):
        place[i] = p
    return [name for name, w, o in want if min(place[n + q] for q in o) < min(place[n + q] for q in w)]


def at_random(keys, want, seed, seconds):
    """one search of pads(): three kinds of unreferenced COMDATs at random -> (kinds, wrong choices), the best within `seconds`"""
    rnd, t1, best = random.Random(seed), time.time(), None
    while time.time() - t1 < seconds and not (best and not best[1]):
        f = [q for q in ((rnd.randrange(1, 60), 1), (rnd.randrange(60), rnd.choice(SIZES)), (rnd.randrange(60), rnd.choice(SIZES))) if q[0]]
        wrong = wrong_choices(keys, want, f)
        if best is None or len(wrong) < len(best[1]):
            best = f, wrong
    return best


def misplaced(symbols, starts, game):
    """(q29x) the CHOICES a finished link did not make as the game's: symbols = {name: address} of its map, starts = {section: address} in the image,
    game = {section: address in the original}. A symbol the map does not have does not count."""
    out = []
    for group, name, _win, _others in CHOICES:
        sym, va = name.rsplit(" ", 1)
        if sym in symbols and group in starts and symbols[sym] - starts[group] + game[group] != int(va, 16):
            out.append(name)
    return out


def shifts(symbols, starts, sections, names):
    """(q29x) runs of code that stands at another place than in the game: [(first address, last, distance, number of names)]. symbols and starts as in
    misplaced(), sections = {name: (address, size)} of the original, names = {address in the game: name in our map}"""
    out, last = [], None
    where = sorted((a, a + n, s) for s, (a, n) in sections.items() if s in starts)
    for va, n in sorted(names.items()):
        s = next((s for a, b, s in where if a <= va < b), None)
        if s is None or n not in symbols:
            continue
        d = symbols[n] - starts[s] + sections[s][0] - va
        if d and last == (s, d):
            out[-1] = (out[-1][0], va, d, out[-1][3] + 1)
        elif d:
            out.append((va, va, d, 1))
        last = (s, d)
    return out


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


def write_lists(res, tsv):
    """(q29x) a recorded link as a table; read_lists() gives it back, so a search for pads needs no second recording"""
    with open(tsv, "w") as f:
        for g, rows in res:
            place = {j: i for i, j in enumerate(order(rows))}
            for j, r in enumerate(rows):
                f.write(f"{g}\t{j}\t{r[0]}\t{r[1]}\t{r[2]:08x}\t{r[3]:#x}\t{r[4]:08x}\t{place[j]}\t{r[5] if len(r) > 5 else 0:08x}\n")


def read_lists(tsv):
    out = collections.OrderedDict()
    with open(tsv) as t:
        for f in (line.rstrip("\n").split("\t") for line in t):
            out.setdefault(f[0], []).append((f[2], int(f[3]), int(f[4], 16), int(f[5], 16), int(f[6], 16), int(f[8], 16) if len(f) > 8 else 0))
    return list(out.items())


def main():
    rsp, tsv, opts = sys.argv[1], sys.argv[2], sys.argv[3:]
    res = lists(rsp, tsv + ".exe", opts or OPTS)
    write_lists(res, tsv)
    print({g: len(r) for g, r in res})


if __name__ == "__main__":
    main()
