"""Merge two adjacent int arguments (lo, hi) of every call of a named function into one 64-bit argument.

A bulk mechanical rewrite for when a function we declared as f(int lo, int hi, ...) really takes an
`unsigned __int64` there (esc67_d4700: C_vt_003AB5D0::Func_D4700(int a, int b, int c) ->
Func_D4700(unsigned __int64 flags, int c): the game reads the mask straight from the stack pair).

    python tools/mergeargs.py Func_D4700 --arity 3 --at 0 src include harness
    python tools/mergeargs.py Func_D4700 --arity 3 --at 0 src include harness --apply

Dry run by default. Only call sites whose two arguments are both integer literals are rewritten:
  (0x105, 0, 3)  -> (0x105, 3)                hi == 0: the low literal alone (it zero-extends)
  (0x105, 8, 3)  -> (0x800000105ULL, 3)       otherwise one 64-bit literal
A negative or signed low literal with hi == 0 is NOT rewritten (it would sign-extend). Every other
site (variables, expressions, declarations `X::f(`) is listed as MANUAL and left unchanged: rewrite
those by hand so each passes the value the original builds (check its disassembly).

Site parsing (comments/literals skipped, receivers, top-level argument split) is tools/swapargs.py's.
"""
import argparse
import re
import sys

from swapargs import code_mask, parse_args, receiver_before, iter_files

INT_LIT = re.compile(r'^(0[xX][0-9A-Fa-f]+|[0-9]+)[uUlL]*$')


def lit_value(s):
    m = INT_LIT.match(s.strip())
    if not m:
        return None
    t = m.group(1)
    return int(t, 16) if t[:2] in ('0x', '0X') else int(t, 10)


def rewrite(text, name, arity, at, path, report):
    mask = code_mask(text)
    pat = re.compile(r'(?<![A-Za-z_0-9])' + re.escape(name) + r'\s*\(')
    edits = []
    for m in pat.finditer(text):
        if not mask[m.start()]:
            continue
        open_idx = m.end() - 1
        close, spans = parse_args(text, open_idx)
        if close is None or len(spans) != arity:
            continue
        op, recv = receiver_before(text, m.start())
        line = text.count('\n', 0, m.start()) + 1
        old = ' '.join(text[m.start():close + 1].split())
        (sl, el), (sh, eh) = spans[at], spans[at + 1]
        lo_txt, hi_txt = text[sl:el].strip(), text[sh:eh].strip()
        lo, hi = lit_value(lo_txt), lit_value(hi_txt)
        if op == '::' or lo is None or hi is None or lo > 0xFFFFFFFF or hi > 0xFFFFFFFF:
            report.append((path, line, 'MANUAL', old, ''))
            continue
        if hi == 0:
            new = lo_txt
        else:
            new = '0x%XULL' % ((hi << 32) | lo)
        lead = text[sl:el][:len(text[sl:el]) - len(text[sl:el].lstrip())]
        edits.append((sl, eh, lead + new))
        report.append((path, line, 'rewrite', old, new))
    if not edits:
        return text, 0
    edits.sort()
    out, pos = [], 0
    for s, e, r in edits:
        out.append(text[pos:s])
        out.append(r)
        pos = e
    out.append(text[pos:])
    return ''.join(out), len(edits)


def rewrite_standins(text, name, ret, path, report):
    """Harness stand-in definitions `<type> Cls::NAME(int a, int b, int c)\\n{ ... }`:
    the parameter pair becomes `unsigned __int64 ab`, `CONV_STACK(a);` becomes `CONV_STACK(ab);`,
    `CONV_STACK(b);` is dropped, and `int a = (int)ab, b = (int)(ab >> 32);` is declared at the top of
    the body so the rest of it is unchanged. With --ret bool the return type changes and
    `return true;` is added before the closing brace."""
    pat = re.compile(r'(?m)^(\w+)(\s+\w+::' + re.escape(name) + r')\(int a, int b, int c\)(\s*\{)')
    out, pos, n = [], 0, 0
    for m in pat.finditer(text):
        # body: from the `{` to its matching `}` (stand-in bodies hold no braces in literals)
        open_idx = m.end() - 1
        depth, i = 0, open_idx
        while i < len(text):
            if text[i] == '{':
                depth += 1
            elif text[i] == '}':
                depth -= 1
                if depth == 0:
                    break
            i += 1
        body = text[open_idx + 1:i]
        body = re.sub(r'CONV_STACK\(a\);', 'CONV_STACK(ab);', body, count=1)
        body = re.sub(r'(?m)^[ \t]*CONV_STACK\(b\);[ \t]*\r?\n', '', body, count=1)
        body = re.sub(r' ?CONV_STACK\(b\);', '', body, count=1)
        nl = '\r\n' if '\r\n' in body else '\n'
        body = nl + '    int a = (int)ab, b = (int)(ab >> 32);' + body
        if ret == 'bool':
            body = body.rstrip(' \t') + '    return true;' + nl
        rtype = ret if ret else m.group(1)
        out.append(text[pos:m.start()])
        out.append(rtype + m.group(2) + '(unsigned __int64 ab, int c)' + m.group(3) + body + '}')
        pos = i + 1
        n += 1
        report.append((path, text.count('\n', 0, m.start()) + 1, 'standin', m.group(0).split('\n')[0], ''))
    out.append(text[pos:])
    return ''.join(out), n


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('name', help='function name (unqualified)')
    ap.add_argument('paths', nargs='+', help='files or directories to scan')
    ap.add_argument('--arity', type=int, required=True, help='only sites with exactly this many arguments')
    ap.add_argument('--at', type=int, default=0, help='zero-based position of the low half (default 0)')
    ap.add_argument('--standins', action='store_true',
                    help='rewrite stand-in definitions `T Cls::NAME(int a, int b, int c) {...}` instead of calls')
    ap.add_argument('--ret', help='with --standins: new return type (bool adds `return true;`)')
    ap.add_argument('--apply', action='store_true', help='write the files (default: dry run)')
    a = ap.parse_args()
    total, manual, changed = 0, 0, []
    for path in iter_files(a.paths):
        norm = path.replace('\\', '/')
        with open(path, 'r', encoding='utf-8', errors='surrogateescape', newline='') as f:
            text = f.read()
        report = []
        if a.standins:
            new, n = rewrite_standins(text, a.name, a.ret, norm, report)
        else:
            new, n = rewrite(text, a.name, a.arity, a.at, norm, report)
        for (p, line, kind, old, nw) in report:
            print(f'{p}:{line}: {kind} {old}' + (f'   -> {nw}' if nw else ''))
            manual += kind == 'MANUAL'
        if n:
            total += n
            changed.append(norm)
            if a.apply:
                with open(path, 'w', encoding='utf-8', errors='surrogateescape', newline='') as f:
                    f.write(new)
    print(f'{total} sites rewritten in {len(changed)} files, {manual} MANUAL'
          + (' (applied)' if a.apply else ' (dry run)'))
    return 0


if __name__ == '__main__':
    sys.exit(main())
