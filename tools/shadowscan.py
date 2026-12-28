"""Shadowed real bodies (esc569/esc571): a function whose real body a src TU defines under one name while the same
TU (its src or its harness files) reaches that address under ANOTHER name, so callers using the other name bind to
a driver stand-in or to an unresolved opaque call instead of the real body.

esc569: src/vehicle/entitytable.cpp defined UnlinkSlot 0x111BD0 as `func_00111BD0` while entitycontacts.h and both callers
said UnlinkSlot, which harness/vehicle/entitytable.drv.cpp defined as an opaque stand-in: renaming the definition and
deleting the stand-in took RetireFinishedSlots 0x111850 from 8 to MATCH.

For every `// FUNCTION: 0x<va>` definition in src/ the tool collects the other names the TU gives that address:
  - declarations with a `// 0x<va>` comment (in include/**, the TU's src file and its harness files), counted only
    when the TU's files actually use the name (call, address taken, cast);
  - function bodies in the TU's harness files whose definition line, or a comment line just above starting with
    `// 0x<va>`, names the address.
Classes (strongest first):
  STANDIN  the TU's harness defines a body under the other name: callers using it reach the stand-in
  ALIAS    the other name is used in the TU but defined nowhere in it: an unresolved (opaque cdecl) call or address
  DUP      the harness defines a body under the SAME name as the src definition (the link keeps the first: LNK4006)
A trailing `disabled` marks a src definition inside `#if 0` / `#ifdef` (a deliberate draft: read the note).
Some splits are deliberate (a body kept apart for a convention): read each row, and compare the TU's harness MATCH
set before and after any rename. Output: stdout + build/reports/shadowscan.tsv.

usage: python tools/shadowscan.py [tu-substr ..] [--va 0x..] [--all]   (--all: also DUP rows)
tests: python tools/test_shadowscan.py"""
import argparse
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEXT_LO, TEXT_HI = 0x11000, 0x2CC200

FUNC_RE = re.compile(r'//\s*FUNCTION:\s*0x([0-9a-fA-F]+)')
HEX_RE = re.compile(r'0x0*([0-9a-fA-F]{5,6})\b')
KEYWORDS = {'if', 'for', 'while', 'switch', 'return', 'sizeof', 'do', 'else', 'case', 'catch', 'defined',
            '__declspec', '__forceinline', 'extern', 'static', 'inline', 'virtual', 'const', 'volatile',
            '__asm'}
TYPES = {'void', 'bool', 'char', 'short', 'int', 'long', 'float', 'double', 'unsigned', 'signed'}
# a comment that names an address: `// 0x<va> ...` (the address first; `called by 0x241A0` names another function)
LEAD_HEX = re.compile(r'^\s*(?:FUNCTION:\s*)?0x0*([0-9a-fA-F]{5,6})\b')


def block_kinds(lines):
    """Per line: True when the line sits at file/class/namespace/extern "C" scope (not inside a function body)."""
    out, stack, prev = [], [], ''
    scope = re.compile(r'\b(?:class|struct|union|namespace|extern\s*"")')
    for line in lines:
        code = re.sub(r'"(?:\\.|[^"\\])*"', '""', line.split('//', 1)[0])
        out.append(all(stack))
        head = code if code.strip() not in ('{', '') else prev
        for ch in code:
            if ch == '{':
                stack.append(bool(scope.search(head)) and not re.search(r'\)\s*(?:const\s*)?$', head.split('{')[0]))
            elif ch == '}' and stack:
                stack.pop()
        if code.strip():
            prev = code
    return out


def strip_attrs(s):
    """Drop __declspec(..), alignas-like attribute calls and string literals that would confuse the name parse."""
    s = re.sub(r'__declspec\s*\([^()]*(?:\([^()]*\)[^()]*)*\)', ' ', s)
    s = re.sub(r'"(?:\\.|[^"\\])*"', '""', s)
    return s


def head_name(line):
    """The (possibly qualified) function name of a declaration/definition head line, or None.
    `int __stdcall Foo::Bar(int a)` -> 'Foo::Bar'; `__declspec(noinline) bool C::IsIdle()` -> 'C::IsIdle'."""
    code = strip_attrs(line.split('//', 1)[0])
    for m in re.finditer(r'((?:[A-Za-z_]\w*\s*::\s*)*~?[A-Za-z_]\w*)\s*\(', code):
        name = re.sub(r'\s+', '', m.group(1))
        s = name.split('::')[-1]
        if s in TYPES or re.fullmatch(r'[A-Z0-9_]+', s):
            continue        # a macro (CONV_STACK(..), HEADER_INLINE) or `void (*fp)(..)`: look further
        if s in KEYWORDS or name.startswith('operator'):
            return None
        # a call statement or an expression, not a head: `x = Foo(`, `return Foo(`
        before = code[:m.start()]
        if '=' in before or '(' in before or 'return' in before.split():
            return None
        return name
    return None


def has_type_before(line, name):
    """True when a return type precedes the name (`int Foo(` yes; `Foo(a);` / `g_clob();` no; ctors `C::C(` yes)."""
    code = strip_attrs(line.split('//', 1)[0])
    i = code.find(short(name) + '(') if short(name) + '(' in code else code.find(short(name))
    before = re.sub(r'\b(?:virtual|static|inline|extern|__forceinline|explicit)\b', ' ', code[:i]).strip()
    before = re.sub(r'(?:[A-Za-z_]\w*::)+$', '', before).strip()
    return bool(before) or '::' in name and short(name) == name.split('::')[-2]


def short(name):
    return name.split('::')[-1]


def preproc_disabled(lines):
    """Per line: True inside an `#if 0` or an `#ifdef X`/`#if defined` block (drafts kept out of the build)."""
    out, stack = [], []      # entries [disabled now, disabled after #else]
    for line in lines:
        s = line.strip()
        if s.startswith('#ifndef'):
            stack.append([False, True])     # `#ifndef B3_X_STANDIN .. #else <stand-in> #endif`
        elif s.startswith('#if'):
            off = bool(re.match(r'#if\s+0\b', s) or s.startswith('#ifdef') or re.match(r'#if\s+defined', s))
            stack.append([off, False] if not off else [True, False])
        elif s.startswith('#else') and stack:
            stack[-1][0] = stack[-1][1]
        elif s.startswith('#endif') and stack:
            stack.pop()
        out.append(any(e[0] for e in stack))
    return out


def live_text(text):
    """The text with `#if 0` / `#ifdef` blocks blanked (line count kept): uses and stand-ins in drafts don't count."""
    lines = text.split('\n')
    return '\n'.join('' if d else l for l, d in zip(lines, preproc_disabled(lines)))


def src_definitions(text):
    """{va: (name, line_no, disabled)} for every `// FUNCTION: 0x<va>` annotation: the next non-comment head line."""
    lines = text.split('\n')
    dis = preproc_disabled(lines)
    defs = {}
    for i, line in enumerate(lines):
        m = FUNC_RE.search(line)
        if not m:
            continue
        va = int(m.group(1), 16)
        # the annotation's own name (`?Name@Class@@..` or a plain `Name`) picks the right head when helpers
        # (static __forceinline wrappers, stand-in prototypes) sit between the annotation and the body
        a = re.match(r'\s*\??(~?[A-Za-z_]\w*)', line[m.end():])
        want = a.group(1) if a and a.group(1) not in ('NONMATCHING', 'MATCH') else None
        if want:
            hit = None
            for j in range(i + 1, min(i + 80, len(lines))):
                if FUNC_RE.search(lines[j]):
                    break
                s = lines[j].strip()
                if s.startswith('//') or s.endswith(';') or '(' not in s:
                    continue
                n = head_name(s)
                if n and short(n) == want:
                    hit = (n, j + 1, dis[i] or dis[j])
                    break
            if hit:
                defs[va] = hit
                continue
        for j in range(i + 1, min(i + 15, len(lines))):
            s = lines[j].strip()
            if not s or s.startswith('//') or s.startswith('#') or s.startswith('/*') or s.startswith('*'):
                continue
            if s.rstrip().endswith(';') and '(' in s and '{' not in s:
                continue        # an extern/helper declaration between the annotation and the body
            if '(' not in s:
                continue        # `extern float g_x;`-style lines, template<> heads, return types on their own line
            n = head_name(s)
            if n:
                defs[va] = (n, j + 1, dis[i] or dis[j])
            break
    return defs


def declarations(text):
    """[(name, va, line_no)] for declaration lines `ret Name(args);   // ... 0x<va> ...` (first code hex in the comment)."""
    out = []
    lines = text.split('\n')
    ok = block_kinds(lines)
    for i, line in enumerate(lines):
        if '//' not in line or '(' not in line or not ok[i]:
            continue
        code, comment = line.split('//', 1)
        if not code.rstrip().endswith(';') or code.lstrip().startswith(('return', '#')):
            continue
        n = head_name(code)
        h = LEAD_HEX.match(comment)
        if n and h and has_type_before(code, n):
            va = int(h.group(1), 16)
            if TEXT_LO <= va < TEXT_HI:
                out.append((n, va, i + 1))
    return out


def bodies(text):
    """[(name, va_or_None, line_no, body_text)] for function definitions in a harness file. The VA comes from the
    head line's comment (`// 0x<va> ..`) or from the comment block just above when one of its lines starts with
    `// 0x<va>` and names the function (`// 0x17DF50 BreakerId stand-in: ..`)."""
    lines = text.split('\n')
    ok = block_kinds(lines)
    out = []
    for i, line in enumerate(lines):
        code = line.split('//', 1)[0]
        if not ok[i] or '(' not in code or code.rstrip().endswith(';') or line.startswith('#'):
            continue
        nxt = code + ' ' + ' '.join(l.split('//', 1)[0] for l in lines[i + 1:i + 4])
        n = head_name(code)
        if not n or not re.search(r'\)\s*(?:const\s*)?\{', nxt) or re.search(r'=\s*\{', code):
            continue
        va = None
        if '//' in line:
            h = LEAD_HEX.match(line.split('//', 1)[1])
            va = int(h.group(1), 16) if h else None
        for k in range(i - 1, max(i - 8, -1), -1):
            s = lines[k].strip()
            if va is not None or not s.startswith('//'):
                break
            # the address next to the name: `// 0x17DF50 BreakerId stand-in`, `// 0x111BD0 C::UnlinkSlot:`,
            # `// BreakerId (0x17DF50) stand-in`; not `// 0x40660 inlines D3DDevice_GetTransform`
            nm = r'(?:[A-Za-z_]\w*::)*' + re.escape(short(n)) + r'\b'
            h = re.match(r'//\s*(?:FUNCTION:\s*)?0x0*([0-9a-fA-F]{5,6})\b[\s(]*' + nm, s) or \
                re.match(r'//\s*' + nm + r'\s*[(:,]?\s*0x0*([0-9a-fA-F]{5,6})\b', s)
            if h:
                va = int(h.group(1), 16)
        if va is not None and not (TEXT_LO <= va < TEXT_HI):
            va = None
        # the body: up to the brace that closes the first one opened
        depth, body = 0, []
        for l in lines[i:i + 400]:
            c = l.split('//', 1)[0]
            body.append(c)
            depth += c.count('{') - c.count('}')
            if depth <= 0 and '{' in ''.join(body):
                break
        out.append((n, va, i + 1, '\n'.join(body)))
    return out


def uses(name, texts):
    """Number of word occurrences of the short name across texts."""
    pat = re.compile(r'(?<![\w])' + re.escape(short(name)) + r'\b')
    return sum(len(pat.findall(re.sub(r'//[^\n]*|/\*.*?\*/', '', t, flags=re.S))) for t in texts)


def scan_tu(src_text, harness, header_decls, show_dup=False):
    """Rows for one TU. src_text: the src file; harness: {basename: text}; header_decls: [(name, va, where)].
    Row: (va, src_name, other_name, cls, where, disabled)."""
    defs = src_definitions(src_text)
    if not defs:
        return []
    harness = {f: live_text(t) for f, t in harness.items()}
    # every body the src file defines (helpers and inline wrappers included): a name defined here is not a shadow
    src_shorts = {short(n) for n, _, _ in defs.values()} | {short(b[0]) for b in bodies(live_text(src_text))}
    tu_texts = [live_text(src_text)] + list(harness.values())
    rows = []
    seen = set()
    hbodies = {f: bodies(t) for f, t in harness.items()}
    for va, (name, _, disabled) in sorted(defs.items()):
        # STANDIN / DUP: harness bodies at this VA (or with the src name)
        calls_src = re.compile(r'(?<![\w:])' + re.escape(short(name)) + r'\s*\(')
        for f, bl in hbodies.items():
            for bname, bva, bline, btext in bl:
                if calls_src.search(btext.split('{', 1)[-1]):
                    continue    # a driver caller of the src body (HarnessEntryN, CallX), not a stand-in for it
                if bva == va and short(bname) != short(name) and short(bname) not in src_shorts:
                    key = (va, short(bname))
                    if key not in seen:
                        seen.add(key)
                        rows.append((va, name, bname, 'STANDIN', '%s:%d' % (f, bline), disabled))
                elif show_dup and not disabled and (bname == name if bva is None else bva == va and
                                                    short(bname) == short(name)):
                    rows.append((va, name, bname, 'DUP', '%s:%d' % (f, bline), disabled))
        # ALIAS: declarations at this VA under another name, used in the TU, defined nowhere in it
        cand = [(n, w) for n, v, w in header_decls if v == va]
        for f, t in [('src', src_text)] + list(harness.items()):
            cand += [(n, '%s:%d' % (f, ln)) for n, v, ln in declarations(t) if v == va]
        for oname, where in cand:
            s = short(oname)
            if s == short(name) or s in src_shorts or (va, s) in seen:
                continue
            defined = any(short(b[0]) == s for bl in hbodies.values() for b in bl)
            ndecl = sum(1 for t in tu_texts for n, _, _ in declarations(t) if short(n) == s)
            if uses(oname, tu_texts) <= ndecl:
                continue        # declared but never used in this TU
            seen.add((va, s))
            rows.append((va, name, oname, 'STANDIN' if defined else 'ALIAS', where, disabled))
    return rows


def tu_harness(rel):
    base = os.path.join(ROOT, 'harness', os.path.splitext(rel)[0])
    out = {}
    for f in sorted(glob.glob(base + '.*cpp')):
        out[os.path.basename(f)] = open(f, encoding='utf-8', errors='replace').read()
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('tus', nargs='*')
    ap.add_argument('--va', action='append', default=[])
    ap.add_argument('--all', action='store_true', help='also DUP rows (harness body with the src name)')
    args = ap.parse_args()
    want = {int(v, 16) for v in args.va}
    hdecls = []
    for h in glob.glob(os.path.join(ROOT, 'include', '**', '*.h'), recursive=True):
        rel = os.path.relpath(h, ROOT).replace('\\', '/')
        hdecls += [(n, v, '%s:%d' % (rel, ln))
                   for n, v, ln in declarations(open(h, encoding='utf-8', errors='replace').read())]
    rows = []
    for src in sorted(glob.glob(os.path.join(ROOT, 'src', '**', '*.cpp'), recursive=True)):
        if '_variant_' in src:
            continue
        rel = os.path.relpath(src, os.path.join(ROOT, 'src')).replace('\\', '/')
        if args.tus and not any(t in rel for t in args.tus):
            continue
        text = open(src, encoding='utf-8', errors='replace').read()
        for r in scan_tu(text, tu_harness(rel), hdecls, args.all):
            if not want or r[0] in want:
                rows.append((rel,) + r)
    os.makedirs(os.path.join(ROOT, 'build', 'reports'), exist_ok=True)
    with open(os.path.join(ROOT, 'build', 'reports', 'shadowscan.tsv'), 'w') as f:
        f.write('tu\tva\tsrc_name\tother_name\tclass\twhere\tdisabled\n')
        for tu, va, n, o, c, w, d in rows:
            line = '%s\t0x%X\t%s\t%s\t%s\t%s\t%s' % (tu, va, n, o, c, w, 'disabled' if d else '')
            f.write(line + '\n')
            print(line)
    print('%d rows -> build/reports/shadowscan.tsv' % len(rows), file=sys.stderr)


if __name__ == '__main__':
    main()
