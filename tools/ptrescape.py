"""Pointer-escape audit of harness stand-ins (esc673, from esc672 rule 7).

Under /LTCG the compiler sees what a callee does with a pointer argument. When a caller passes the address of a
stack local and the callee only reads through it (ShadowDrawSegments 0x43570), the local does not escape: the
caller may hoist loads above the local's stores and order them freely. A harness stand-in that stores the pointer
into a sink global (`g_s = (int)seg2`) makes the local escape and blocks that (0x19A7C0 scored 27 in its harness
while matching in the whole-program link; with the real body linked 0x19A7C0 and 0x19A3E0 both MATCH).

For every NONMATCHING target with a harness build (build/harness/src__*/case.dll + case.map; no compile) the tool
walks the game caller and ours, finds the direct calls that receive the ADDRESS OF A STACK LOCAL (a register or
pushed value set by `lea r, [esp+k]` / `lea r, [ebp-k]`), pairs the callees like rocallee.py (by name, then by
order), and follows the pointer through each callee (straight-line taint walk, transitive into direct callees):
  K  kept: the pointer value is stored into non-stack memory, or handed to code the compiler cannot see
     (indirect call, library / non-LTCG function)
  T  written through: a store whose base is the pointer (the callee fills the caller's local)
  R  only read (or unused)
Statuses:
  ESCAPES-OURS     game R or T, our stand-in K: the stand-in makes the caller's local escape. Fix: link the real
                   body (an extra harness file that #includes the src file, as harness/score/scoreshadow.shadow.cpp)
                   or read through the pointer (`g_s = *(const int *)p`); for game T, write through it instead.
  PINNED-OURS      (h3s) neither side keeps the pointer in its code, but our callee's body (or one it hands the
                   pointer to) carries CONV_STACK(p) / CONV_STACK_ASM(p) / CONV_EXPOSE(p) on a pointer or reference
                   parameter, or CONV_STACK_THIS(): the pin takes the parameter's address, emits nothing, and the
                   caller's locals still escape (0x1C2210 53 -> MATCH without the pins of 0x1C7710; 0x120F30,
                   0x1A55D0 with the real callee). Found in the source: the TU's harness files plus what they include.
                   Fix: link the unpinned real body, or drop the pin if the callee keeps its convention without it.
  KEPT-BY-GAME     game K, ours R/T: our stand-in is too transparent (store the pointer into a sink)
  (pairs that agree are counted; --all lists them)
Columns: nm_caller_vas = `va:score` (scored now from the last harness build), our_body = file:line of our callee,
pins = its pointer pins (`@file:line` = in a callee it forwards to), real_body = MATCH + the TU that holds the real
body, `(linked)` when the build already uses the src/ body, NM = the src body does not match either.
The walk is linear (no CFG) and conservative towards K on unknown stack depth, so read each row against the
game's disassembly before acting. Keep a stand-in change only if no MATCH in the TU is lost.

usage: python tools/ptrescape.py [--tu SUBSTR ...] [--va 0x19A7C0 ...] [--callee 0x43570 ...] [--all] [--lowprio]
Writes build/reports/ptrescape.tsv. ~20 s tree-wide.
"""
import argparse
import csv
import json
import os
import re
import sys

import capstone

sys.path.insert(0, os.path.dirname(__file__))
import harness  # noqa: E402
import repo_paths  # noqa: E402
import xmmclobber as XC  # noqa: E402
import rocallee as RO  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
X86 = capstone.x86
GPR = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp')
SUB = {}
for _r, _subs in (('eax', 'ax al ah'), ('ecx', 'cx cl ch'), ('edx', 'dx dl dh'), ('ebx', 'bx bl bh'),
                  ('esi', 'si'), ('edi', 'di'), ('ebp', 'bp')):
    SUB[_r] = _r
    for _s in _subs.split():
        SUB[_s] = _r


class Walk:
    """One image. sites(va) = the direct calls of a caller that receive stack addresses;
    follow(va, regs, slots) = what the callee does with the tainted incoming values."""

    def __init__(self, side):
        self.side, self.memo, self.busy, self.retn = side, {}, set(), {}

    def ret_pop(self, va):
        """Bytes the callee pops (`ret N`), 0 for plain ret, None if unknown."""
        if va not in self.retn:
            n = None
            try:
                ins, _, _ = self.side.insns(va)
            except Exception:  # noqa: BLE001
                ins = []
            for i in ins:
                if i.mnemonic == 'ret':
                    n = i.operands[0].imm if i.operands else 0
                    break
            self.retn[va] = n
        return self.retn[va]

    def walk(self, va, regs=(), slots=(), caller=False):
        """Linear walk. caller=True: taint source = stack addresses (lea). Returns (events, keep, through):
        events = [(kind, target, at, regs, slots)] per call with taint; keep/through = first reason or None."""
        ins, lo, hi = self.side.insns(va)
        tables = [i.operands[0].mem.disp & 0xFFFFFFFF for i in ins
                  if i.mnemonic == 'jmp' and i.operands and i.operands[0].type == X86.X86_OP_MEM
                  and i.operands[0].mem.index and lo <= (i.operands[0].mem.disp & 0xFFFFFFFF) < hi]
        if tables:
            ins = [i for i in ins if i.address < min(tables)]
        T = set(regs)
        fresh = set()                           # registers this function wrote itself
        popped = {i.reg_name(i.operands[0].reg) for i in ins if i.mnemonic == 'pop' and i.operands
                  and i.operands[0].type == X86.X86_OP_REG} & {'ebx', 'esi', 'edi', 'ebp'}
        tstack = {4 + 4 * s for s in slots}     # entry-relative offsets holding a tainted value
        d = 0                                   # esp - entry esp, None = unknown
        frames = {}                             # frame register -> entry-relative offset it holds
        pending = []                            # taint of the pushes since the last call (outgoing arguments)
        tgt_d, prev_term = {}, False
        events, keep, through = [], None, None

        def off(mem, i):
            """Entry-relative offset of a stack memory operand, 'stack' if stack but unknown, else None."""
            b = i.reg_name(mem.base) if mem.base else None
            if b == 'esp':
                return (d + mem.disp) if d is not None and not mem.index else 'stack'
            if b in frames:
                return (frames[b] + mem.disp) if not mem.index else 'stack'
            return None

        for i in ins:
            if i.address in tgt_d and prev_term:
                d = tgt_d[i.address]
            prev_term = False
            m, ops = i.mnemonic, i.operands
            ct = XC.call_target(i, lo, hi)
            if ct is not None:
                kind, t = ct
                sl = tuple(k for k, tn in enumerate(reversed(pending)) if tn)
                # an indirect call takes no register the function did not set itself (a stale incoming
                # register is not an argument of `g_fp()`); direct callees are followed, so stale ones are safe
                rg = tuple(sorted(r for r in T if r != 'ebp' and (kind != 'opaque' or r in fresh)))
                if rg or sl:
                    events.append((kind, t, i.address, rg, sl))
                if kind == 'tail' or m == 'jmp':
                    prev_term = True
                    continue
                pending = []
                T -= {'eax', 'ecx', 'edx'}
                pop = self.ret_pop(t) if kind == 'direct' else None
                if d is not None:
                    d = d + pop if pop is not None else (d if kind == 'direct' else None)
                continue
            if m.startswith('j'):
                if ops and ops[0].type == X86.X86_OP_IMM and ops[0].imm > i.address:
                    tgt_d.setdefault(ops[0].imm, d)
                prev_term = m == 'jmp'
                continue
            if m == 'ret':
                prev_term = True
                continue
            if m == 'push':
                tn = False
                if ops[0].type == X86.X86_OP_REG:
                    tn = SUB.get(i.reg_name(ops[0].reg)) in T
                elif ops[0].type == X86.X86_OP_MEM:
                    tn = off(ops[0].mem, i) in tstack
                if d is not None:
                    d -= 4
                    (tstack.add if tn else tstack.discard)(d)
                # a callee-saved register the function has not written yet and pops again later is being
                # SAVED, not passed (a stale caller value in ESI is no argument of the calls that follow)
                saved = ops[0].type == X86.X86_OP_REG and i.reg_name(ops[0].reg) in popped \
                    and i.reg_name(ops[0].reg) not in fresh
                pending.append(tn and not saved)
                continue
            if m == 'pop':
                r = SUB.get(i.reg_name(ops[0].reg)) if ops[0].type == X86.X86_OP_REG else None
                tn = d is not None and d in tstack
                if d is not None:
                    tstack.discard(d)
                    d += 4
                if pending:
                    pending.pop()
                if r:
                    (T.add if tn else T.discard)(r)
                    frames.pop(r, None)
                continue
            if m in ('sub', 'add', 'and') and ops and ops[0].type == X86.X86_OP_REG \
                    and i.reg_name(ops[0].reg) == 'esp':
                if m == 'and' or ops[1].type != X86.X86_OP_IMM:
                    d = None
                elif d is not None:
                    d += ops[1].imm if m == 'add' else -ops[1].imm
                    if m == 'add':
                        pending = pending[:max(0, len(pending) - ops[1].imm // 4)]
                continue
            if m == 'leave':
                d = frames.get('ebp', None)
                if d is not None:
                    d += 4
                continue
            # memory stores
            sb = RO.store_base(i)
            if sb is not None:
                dst = next(op for op in ops if op.type == X86.X86_OP_MEM) if not RO.STRING.match(m) else None
                o = off(dst.mem, i) if dst is not None else None
                src = ops[1] if len(ops) > 1 else None
                src_t = src is not None and src.type == X86.X86_OP_REG and SUB.get(i.reg_name(src.reg)) in T \
                    and m in ('mov', 'add', 'or', 'xchg')
                if dst is not None and o is not None:
                    if o != 'stack':
                        (tstack.add if src_t else tstack.discard)(o)
                else:
                    if src_t and keep is None:
                        keep = 'store@%#x' % i.address
                    if (SUB.get(sb[0]) in T or SUB.get(sb[1]) in T) and through is None:
                        through = 'store@%#x' % i.address
                continue
            # register writes
            if not ops or ops[0].type != X86.X86_OP_REG:
                continue
            try:
                _, wr = i.regs_access()
            except capstone.CsError:
                wr = []
            dreg = SUB.get(i.reg_name(ops[0].reg))
            written = {SUB.get(i.reg_name(r)) for r in wr} - {None}
            if m in ('cmp', 'test') or dreg is None:
                for r in written:
                    T.discard(r)
                continue
            tn = None
            if m == 'mov' and len(ops) == 2:
                s = ops[1]
                if s.type == X86.X86_OP_REG:
                    sr = i.reg_name(s.reg)
                    if sr == 'esp':
                        tn = caller
                        if d is not None:
                            frames[dreg] = d
                    else:
                        tn = SUB.get(sr) in T
                        if dreg in frames and sr != 'esp':
                            frames.pop(dreg, None)
                elif s.type == X86.X86_OP_MEM:
                    o = off(s.mem, i)
                    tn = o is not None and o != 'stack' and o in tstack
                    frames.pop(dreg, None)
                else:
                    tn = False
                    frames.pop(dreg, None)
            elif m == 'lea':
                s = ops[1].mem
                b = i.reg_name(s.base) if s.base else None
                x = i.reg_name(s.index) if s.index else None
                if b == 'esp' or b in frames:
                    tn = caller
                else:
                    tn = SUB.get(b) in T or SUB.get(x) in T
            elif m in ('add', 'sub', 'or', 'adc') and len(ops) == 2:
                s = ops[1]
                tn = dreg in T or (s.type == X86.X86_OP_REG and SUB.get(i.reg_name(s.reg)) in T)
                if dreg in frames:
                    tn = None
            elif m in ('inc', 'dec'):
                tn = dreg in T
            else:
                tn = False
            if tn is None:
                continue
            if dreg in frames and m != 'mov':
                continue
            for r in written - {dreg}:
                T.discard(r)
            (T.add if tn else T.discard)(dreg)
            fresh.add(dreg)
        return events, keep, through

    def sites(self, va):
        ev, _, _ = self.walk(va, caller=True)
        return [e for e in ev if e[0] in ('direct', 'tail')]

    def follow(self, va, regs, slots, depth=0):
        """(keep, through) reasons for a callee given tainted incoming registers / stack-argument slots."""
        key = (va, regs, slots)
        if key in self.memo:
            return self.memo[key]
        if not self.side.is_ltcg(va):
            return (('lib@%#x' % va) if slots else None, None)
        if key in self.busy or depth > 6:
            return ('cycle@%#x' % va, None)
        self.busy.add(key)
        try:
            ev, keep, through = self.walk(va, regs, slots)
        except Exception as e:  # noqa: BLE001
            ev, keep, through = [], 'error:%s' % type(e).__name__, None
        for kind, t, at, rg, sl in ev:
            if keep and through:
                break
            if kind == 'opaque':
                # an indirect call: the compiler knows nothing; pushed pointers (and `this` in ECX) escape
                if (sl or 'ecx' in rg) and keep is None:
                    keep = 'indirect@%#x' % at
                continue
            k2, t2 = self.follow(t, rg, sl, depth + 1)
            if k2 and keep is None:
                keep = k2 if k2.startswith(('lib', 'cycle', 'indirect', 'error')) else 'callee@%#x' % t
            if t2 and through is None:
                through = 'callee@%#x' % t
        self.busy.discard(key)
        self.memo[key] = (keep, through)
        return self.memo[key]


    def reached(self, va, regs, slots, out=None, depth=0):
        """{function: (regs, slots)} of every followed callee that receives the pointer, `va` included."""
        out = {} if out is None else out
        if va in out or depth > 6 or not self.side.is_ltcg(va):
            return out
        out[va] = (regs, slots)
        try:
            ev, _, _ = self.walk(va, regs, slots)
        except Exception:  # noqa: BLE001
            return out
        for kind, t, _at, rg, sl in ev:
            if kind != 'opaque':
                self.reached(t, rg, sl, out, depth + 1)
        return out


# ------------------------------------------------------------------------------------- source-level pins (h3s)
PIN_RE = re.compile(r'\bCONV_(STACK_THIS|STACK_ASM|STACK|EXPOSE)\s*\(\s*(\w*)\s*\)')
INC_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]+"([^"]+)"', re.M)


def split_params(sig):
    """'const CVec4 *a, int n' -> [('const CVec4 *a', 'a'), ('int n', 'n')] (nested parentheses kept together)."""
    out, depth, cur = [], 0, ''
    for c in sig + ',':
        if c == ',' and depth == 0:
            m = re.search(r'(\w+)\s*(?:\[[^\]]*\]\s*)*$', cur.split('=')[0].strip())
            if m:
                out.append((cur.strip(), m.group(1)))
            cur = ''
            continue
        depth += (c in '(<') - (c in ')>')
        cur += c
    return out


def disabled_lines(text):
    """Line numbers inside `#if 0` blocks (their #else part is live)."""
    out, stack = set(), []
    for n, line in enumerate(text.split('\n'), 1):
        s = line.strip()
        if re.match(r'#\s*if', s):
            stack.append(bool(re.match(r'#\s*if\s+0\b', s)))
        elif re.match(r'#\s*else', s) and stack:
            stack[-1] = False
        elif re.match(r'#\s*endif', s) and stack:
            stack.pop()
        elif any(stack):
            out.add(n)
    return out


def pointer_pins(path):
    """[{name, line, pins}] for every function body in `path`; pins = ['STACK(p)', 'STACK_THIS', ..] on `this` or
    on parameters declared as a pointer, reference or array. Pins on value parameters and locals are left out:
    they do not touch what the caller's pointer points to."""
    import standinaudit as SA
    out, dead = [], None
    for dd in SA.iter_defs(path):
        if dead is None:
            dead = disabled_lines(dd['raw'])
        if dd['line'] in dead:
            continue
        pins = []
        found = PIN_RE.findall(dd['body'])
        if found:
            head = SA.strip_comments(dd['raw'][dd['pos']:dd['pos'] + 2000])
            sig = head[head.find('(') + 1:head.find('{')]
            sig = sig[:sig.rfind(')')]
            ptr = {n for decl, n in split_params(sig) if re.search(r'[*&\[]', decl)}
            for kind, arg in found:
                if kind == 'STACK_THIS':
                    pins.append('STACK_THIS')
                elif arg in ptr:
                    pins.append('%s(%s)' % (kind, arg))
        out.append({'name': dd['name'], 'line': dd['line'], 'pins': pins})
    return out


def symbol_matches(sym, name):
    """Does the definition name (`A::f` or `f`) belong to the map symbol?"""
    parts = name.split('::')
    if XC.short(sym) != parts[-1]:
        return False
    if len(parts) == 1 or not sym.startswith('?'):
        return True
    scope = sym[1:].split('@@')[0].split('@')[1:]
    return parts[-2] in scope


class Pins:
    """Bodies (with their pointer pins) visible to one TU's harness build: its files and what they #include."""

    def __init__(self):
        self.files, self.incs = {}, {}

    def defs(self, path):
        if path not in self.files:
            try:
                self.files[path] = pointer_pins(path)
            except OSError:
                self.files[path] = []
        return self.files[path]

    def closure(self, cases):
        todo = [os.path.normpath(os.path.abspath(p)) for p in cases]
        seen = dict.fromkeys(todo)
        while todo:
            p = todo.pop()
            if p not in self.incs:
                try:
                    txt = open(p, encoding='utf-8', errors='replace').read()
                except OSError:
                    txt = ''
                r = []
                for inc in INC_RE.findall(txt):
                    for base in (os.path.dirname(p), os.path.join(ROOT, 'include'), os.path.join(ROOT, 'harness'),
                                 os.path.join(ROOT, 'src'), ROOT):
                        q = os.path.normpath(os.path.join(base, inc))
                        if os.path.isfile(q):
                            r.append(q)
                            break
                self.incs[p] = r
            for q in self.incs[p]:
                if q not in seen:
                    seen[q] = None
                    todo.append(q)
        return list(seen)

    def lookup(self, sym, paths):
        """[(path, def)] of the bodies that can be the map symbol `sym`; qualified names win over bare ones."""
        hit = [(p, d) for p in paths for d in self.defs(p) if symbol_matches(sym, d['name'])]
        qual = [h for h in hit if '::' in h[1]['name']]
        return qual or hit


def rel(p):
    return os.path.relpath(p, ROOT).replace('\\', '/')


def pin_applies(pins, regs, slots):
    """A STACK pin homes the parameter on the stack, so only a pointer passed there can be the pinned one."""
    return [p for p in pins if slots or p == 'STACK_THIS' and regs or p.startswith('EXPOSE') and regs]


def verdict(k, t):
    return 'K' if k else 'T' if t else 'R'


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--tu', nargs='*', default=[])
    ap.add_argument('--va', nargs='*', default=[])
    ap.add_argument('--callee', nargs='*', default=[])
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--all', action='store_true', help='also list pairs that agree')
    ap.add_argument('--lowprio', action='store_true', help='include TUs of build/lowprio_tus.txt')
    ap.add_argument('--no-pins', action='store_true', help='skip the source-level CONV_* pin scan')
    ap.add_argument('--matches', action='store_true', help='check MATCH functions too (stand-in hygiene)')
    ap.add_argument('--out', help='default build/reports/ptrescape.tsv; ptrescape_part.tsv for a filtered run')
    a = ap.parse_args()
    if not a.out:                               # a filtered run must not replace the tree-wide list
        part = a.tu or a.va or a.callee
        a.out = os.path.join(ROOT, 'build', 'reports', 'ptrescape_part.tsv' if part else 'ptrescape.tsv')
    want = {int(v, 0) for v in a.va}
    wcallee = {int(v, 0) for v in a.callee}
    low = set()
    lp = os.path.join(ROOT, 'build', 'lowprio_tus.txt')
    if os.path.exists(lp) and not a.lowprio:
        low = {line.strip().replace('\\', '/')[4:] if line.strip().replace('\\', '/').startswith('src/')
               else line.strip().replace('\\', '/') for line in open(lp) if line.strip()}

    import standinaudit as SA
    import datacheck
    import dllcmp
    names = {}
    sf, _ = SA.symbols()
    names.update(sf)
    for va, (n, tu, _a) in SA.src_functions(set()).items():
        if n:
            names.setdefault(va, n)
    nogl = set()
    for p in SA.files('harness/**/*.nogl.cpp'):
        nogl |= {dd['name'].split('::')[-1] for dd in SA.iter_defs(p)}
    score = RO.load_scores()
    orig = Xbe(repo_paths.orig('default.xbe'))
    gside = XC.Side(lambda va, n: orig.read_va(va, n), harness.original_function_starts(), XC.in_ltcg)
    game = Walk(gside)

    ledger = json.load(open(os.path.join(ROOT, 'build', 'progress.json')))
    tus = ledger.get('files') or ledger
    agg, nfun, cnt = {}, 0, {}
    matched = {}                                # va -> TU whose body MATCHes (or None) from the ledger
    for tu, entry in tus.items():
        for k, v in (entry.get('results') or {}).items() if isinstance(entry, dict) else ():
            matched[int(k, 16)] = tu.replace('\\', '/') if v == 'MATCH' else None
    pins, fresh = Pins(), {}
    for tu, entry in sorted(tus.items()):
        if not isinstance(entry, dict) or 'results' not in entry:
            continue
        relp = tu.replace('\\', '/')
        if a.tu and not any(t in relp for t in a.tu):
            continue
        if relp in low:
            continue
        bad = {int(k, 16) for k, v in entry['results'].items()
               if v != 'symbol not found' and (a.matches or v != 'MATCH')}
        if want:
            bad &= want
        if not bad:
            continue
        outdir = os.path.join(ROOT, 'build', 'harness', 'src__' + os.path.splitext(relp)[0].replace('/', '__'))
        dll, mapf = os.path.join(outdir, 'case.dll'), os.path.join(outdir, 'case.map')
        if not os.path.exists(dll) or not os.path.exists(mapf):
            continue
        try:
            files, targets = datacheck.tu_targets(relp.replace('/', os.sep))
        except (SystemExit, Exception):  # noqa: BLE001
            continue
        paths = None                            # source closure of the TU's harness build, read when needed
        syms = harness.map_symbols(mapf)
        libobj = set()
        for line in open(mapf, errors='replace'):
            m = re.match(r'\s*[0-9a-f]{4}:[0-9a-f]{8}\s+\S+\s+([0-9a-f]{8})\s+f?\s*i?\s+(\S+)\s*$', line)
            if m and (':' in m.group(2) or m.group(2).startswith('crt_')):
                libobj.add(int(m.group(1), 16))
        _, tva, text = harness.pe_text(dll)
        byaddr = {}
        for s, v in syms.items():
            byaddr.setdefault(v, s)
        opaque = frozenset(libobj | {v for v, s in byaddr.items() if XC.short(s) in nogl})
        ostarts = sorted(set(v for v in syms.values() if tva <= v < tva + len(text)))
        oside = XC.Side(lambda va, n, t=text, b=tva: t[va - b:va - b + n], ostarts,
                        lambda va, b=tva, t=text, op=opaque: b <= va < b + len(t) and va not in op)
        ours = Walk(oside)
        tset = {int(v, 16) for v, _ in targets}
        for va_s, name in targets:
            va = int(va_s, 16)
            if va not in bad:
                continue
            cand = [s for s in syms if name in s]
            if len(cand) > 1 and name in syms:
                cand = [name]
            if len(cand) != 1:
                continue
            sva = syms[cand[0]]
            nfun += 1
            try:
                gsites, osites = game.sites(va), ours.sites(sva)
            except Exception:  # noqa: BLE001
                continue
            # per callee: the union of tainted registers / slots over the caller's sites
            def by_callee(sites):
                out = {}
                for _k, t, _at, rg, sl in sites:
                    e = out.setdefault(t, (set(), set()))
                    e[0].update(rg)
                    e[1].update(sl)
                return out
            gby, oby = by_callee(gsites), by_callee(osites)
            pairs, gl, ol = [], [], list(oby)
            for g in gby:
                gs = names.get(g, '').split('::')[-1]
                hit = next((o for o in ol if gs and XC.short(byaddr.get(o, '')) == gs), None)
                if hit is None:
                    gl.append(g)
                else:
                    ol.remove(hit)
                    pairs.append((g, hit, 'name'))
            if gl and len(gl) == len(ol):
                pairs += [(g, o, 'order') for g, o in zip(gl, ol)]
            for g, o, how in pairs:
                if wcallee and g not in wcallee:
                    continue
                if not XC.in_ltcg(g):
                    continue
                gk, gt = game.follow(g, tuple(sorted(gby[g][0])), tuple(sorted(gby[g][1])))
                ok, ot = ours.follow(o, tuple(sorted(oby[o][0])), tuple(sorted(oby[o][1])))
                gv, ov = verdict(gk, gt), verdict(ok, ot)
                body, pinned = '-', []
                if not a.no_pins:
                    if paths is None:
                        paths = pins.closure(files)
                    for f, (rg, sl) in ours.reached(o, tuple(sorted(oby[o][0])), tuple(sorted(oby[o][1]))).items():
                        for p, dd in pins.lookup(byaddr.get(f, '?'), paths):
                            at = '%s:%d' % (rel(p), dd['line'])
                            if f == o and body == '-':
                                body = at
                            got = pin_applies(dd['pins'], rg, sl)
                            if got:
                                pinned.append('%s%s' % (','.join(got), '' if f == o else '@' + at))
                st = 'ESCAPES-OURS' if ov == 'K' and gv != 'K' else 'KEPT-BY-GAME' if gv == 'K' and ov != 'K' \
                    else 'PINNED-OURS' if pinned and gv != 'K' else 'SAME'
                if va not in fresh:
                    try:
                        oi, oimg = dllcmp.game_insns(va)
                        ni = harness.func_insns(text[sva - tva:], sva, next((s for s in ostarts if s > sva), None))
                        fresh[va] = harness.score(oi, ni, oimg, (tva - 0x1000, tva + 0x1000000))
                    except Exception:  # noqa: BLE001
                        fresh[va] = score.get(va)
                key = (st, relp, g, byaddr.get(o, '?'))
                e = agg.setdefault(key, {'gv': gv, 'ov': ov, 'gw': gk or gt, 'ow': ok or ot, 'cl': set(),
                                         'how': how, 'src': g in tset, 'body': body, 'pins': ' '.join(pinned) or '-',
                                         'args': 'regs=%s slots=%s' % (','.join(sorted(gby[g][0])) or '-',
                                                                       ','.join(map(str, sorted(gby[g][1]))) or '-')})
                e['cl'].add(va)
    rows = []
    for (st, relp, g, osym), e in agg.items():
        cnt[st] = cnt.get(st, 0) + 1
        if st == 'SAME' and not a.all:
            continue
        best = min((fresh[c] for c in e['cl'] if fresh.get(c) is not None), default=None)
        real = '-' if g not in matched else 'MATCH ' + matched[g] if matched[g] else 'NM'
        if e['body'].startswith('src/') and real != '-':
            real = real.split()[0] + ' (linked)'
        rows.append((st, relp, g, names.get(g, '-'), osym, e['gv'], e['ov'], e['gw'] or '-', e['ow'] or '-',
                     len(e['cl']), best, ' '.join('%#x:%s' % (c, fresh.get(c, '-')) for c in sorted(e['cl'])),
                     e['how'] + ('/src' if e['src'] else ''), e['args'], e['body'], e['pins'], real))
    order = {'ESCAPES-OURS': 0, 'PINNED-OURS': 1, 'KEPT-BY-GAME': 2, 'SAME': 3}
    rows.sort(key=lambda r: (order[r[0]], r[10] if r[10] is not None else 10 ** 9, -r[9], r[2]))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, 'w', encoding='utf-8') as f:
        f.write('status\ttu\tcallee\tcallee_name\tour_symbol\tgame\tours\tgame_why\tour_why\tnm_callers'
                '\tbest_score\tnm_caller_vas\tpairing\tstack_addr_args\tour_body\tpins\treal_body\n')
        for r in rows:
            f.write('\t'.join(('%#x' % x) if i == 2 else ('-' if x is None else str(x)) for i, x in enumerate(r))
                    + '\n')
    print('%d functions checked; callee pairs taking a stack address: %s -> %s'
          % (nfun, ' '.join('%s=%d' % kv for kv in sorted(cnt.items())), os.path.relpath(a.out, ROOT)))
    for r in rows if a.all else rows[:a.top]:
        print('%-12s %s %#08x %s g=%s o=%s ours:%s [%s] | %s | pins: %s | real: %s' % (
            r[0], r[1][:-4], r[2], r[3][:28], r[5], r[6], r[8], r[11][:48], r[14], r[15], r[16]))


if __name__ == '__main__':
    main()
