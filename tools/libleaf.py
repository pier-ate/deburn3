"""(esc689) C-linkage library stand-ins that LTCG can see through.

usage: python tools/libleaf.py [tu-substr ..] [--all]

A CRT / RenderWare / XAPI function is outside the game's LTCG part: its callers know nothing about what it reads,
writes or clobbers. A harness stand-in for one that is compiled with /GL and makes no opaque call is a leaf whose
exact effects LTCG propagates to the caller (hud_text_standins.h's `_snprintf`: CB3HUDTimer::Refresh 0x5A640
scheduled one store early, 6 -> MATCH with the stand-in in a `<tu>.<name>.nogl.cpp` file).

Reads the last harness builds (build/harness/src__*/case.map + case.dll, no compile). A row is an `extern "C"`
function (map name `_x`, no `?`/`@`) defined by a case object whose body reaches `ret` without a `call`, and
whose name is not defined in one of the TU's harness/<tu>.*.nogl.cpp files. Columns: tu, symbol, bytes, the TU's
NONMATCHING count (build/progress.json). Without --all only TUs that still have a NONMATCHING function are
listed. -> build/reports/libleaf.tsv; ~10 s.

Act on a row by moving the stand-in to a `.nogl.cpp` case file (keep its escapes and buffer writes), then
re-score the TU; keep it only with no MATCH lost. A stand-in that already calls `g_fp()` is not listed: it is
opaque for registers and memory (a non-/GL copy can still differ: its argument pointers escape).
"""
import json
import os
import re
import struct
import sys

from capstone import Cs, CS_ARCH_X86, CS_MODE_32

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = 0x10000000
SKIP = re.compile(r'^_(HarnessEntry|DllMain|_?crt_|_?all|_?aull|_?chkstk|_?ftol|memcpy$|memset$|_?purecall|atexit$|_fltused)')


def sections(dll):
    pe = struct.unpack_from('<I', dll, 0x3C)[0]
    nsec = struct.unpack_from('<H', dll, pe + 6)[0]
    opt = struct.unpack_from('<H', dll, pe + 20)[0]
    out = []
    for i in range(nsec):
        vs, va, rs, rp = struct.unpack_from('<IIII', dll, pe + 24 + opt + i * 40 + 8)
        out.append((va, vs, rp))
    return out


def is_leaf(md, dll, secs, va):
    """(leaf, size): no call/indirect jmp before the first ret."""
    rva = va - BASE
    off = next((rp + rva - sva for sva, vs, rp in secs if sva <= rva < sva + vs), None)
    if off is None:
        return None, 0
    far = va
    for ins in md.disasm(dll[off:off + 4000], va):
        m = ins.mnemonic
        if m == 'call':
            return False, 0
        if m.startswith('j'):
            if not re.fullmatch(r'0x[0-9a-f]+', ins.op_str):
                return False, 0             # indirect jump: a tail call
            t = int(ins.op_str, 16)
            if m == 'jmp' and not (va <= t <= ins.address + 4000):
                return False, 0             # tail call out of the body
            far = max(far, t)
        if m in ('ret', 'retn') and ins.address >= far:
            return True, ins.address + ins.size - va
        if m == 'int3':
            break
    return None, 0


def nogl_names(tu):
    d = os.path.join(ROOT, 'harness', os.path.dirname(tu))
    base = os.path.basename(tu)
    text = ''
    if os.path.isdir(d):
        for f in os.listdir(d):
            if f.startswith(base + '.') and f.endswith('.nogl.cpp'):
                text += open(os.path.join(d, f), errors='replace').read()
    return text


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    show_all = '--all' in sys.argv
    hroot = os.path.join(ROOT, 'build', 'harness')
    nonmatch = {}
    try:
        prog = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))
        for path, rec in prog.get('files', {}).items():
            tu = re.sub(r'\.cpp$', '', path.replace('\\', '/'))
            n = sum(1 for s in (rec.get('results') or {}).values() if s != 'MATCH')
            if n:
                nonmatch[tu] = n
    except (OSError, ValueError):
        prog = None
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    rows = []
    for name in sorted(os.listdir(hroot)):
        if not name.startswith('src__'):
            continue
        tu = name[5:].replace('__', '/')
        if args and not any(a in tu for a in args):
            continue
        mp = os.path.join(hroot, name, 'case.map')
        dp = os.path.join(hroot, name, 'case.dll')
        if not (os.path.isfile(mp) and os.path.isfile(dp)):
            continue
        nm = nonmatch.get(tu, 0)
        if prog is not None and nonmatch and not nm and not show_all:
            continue
        dll = open(dp, 'rb').read()
        secs = sections(dll)
        nogl = None
        for line in open(mp, errors='replace').read().splitlines():
            p = line.split()
            if len(p) < 5 or not re.fullmatch(r'[0-9a-fA-F]{8}', p[2]) or p[3] != 'f':
                continue
            sym, obj = p[1], p[-1]
            if not sym.startswith('_') or '?' in sym or '@' in sym or '$' in sym or SKIP.match(sym):
                continue
            if not re.fullmatch(r'case\d*\.obj', obj):
                continue
            leaf, size = is_leaf(md, dll, secs, int(p[2], 16))
            if not leaf:
                continue
            if nogl is None:
                nogl = nogl_names(tu)
            if re.search(r'\b%s\s*\(' % re.escape(sym[1:]), nogl):
                continue
            rows.append((tu, sym[1:], size, nm))
    out = os.path.join(ROOT, 'build', 'reports', 'libleaf.tsv')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, 'w') as f:
        f.write('tu\tsymbol\tbytes\ttu_nonmatching\n')
        for r in rows:
            f.write('%s\t%s\t%d\t%d\n' % r)
    for r in rows:
        print('%-44s %-28s %4d bytes  nonmatching %d' % r)
    print('%d rows -> build/reports/libleaf.tsv' % len(rows))


if __name__ == '__main__':
    main()
