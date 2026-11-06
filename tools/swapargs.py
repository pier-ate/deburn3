"""Swap two argument positions of every call / declaration of a named function in C/C++ sources.

A bulk mechanical rewrite for when a function's real parameter order turns out to differ from ours
(esc46_sib / esc47_freeorder: CFeTexDict::Free(void *mem, int layer) -> Free(int layer, void *mem)).

    python tools/swapargs.py Free --arity 2 --receiver "g_feTexDict|dict|CFeTexDict" src include harness
    python tools/swapargs.py Free --arity 2 ... --apply

Dry run by default: lists every site it would change (file:line, receiver, old -> new). --apply writes.

--rename NEW also renames NAME at every matched site (esc270: the out-of-line definitions
`CFeTexDict::Alloc(int parent, int layer)` -> `CFeTexDict::AllocNode(int layer, int parent)`, with
--receiver "^:*CFeTexDict$" so only the qualified definitions are touched, while the call sites keep
calling a forceinline Alloc(parent, layer) wrapper). Tests: python tools/test_swapargs.py

What counts as a site: the identifier NAME at a word boundary followed by `(`, outside comments and
string/char literals (calls inside #define bodies are included). The text before it decides the form:
  bare      `Free(`                    receiver ''
  member    `x.Free(`, `p->Free(`      receiver = the expression before `.`/`->` (balanced (), [])
  qualified `CFeTexDict::Free(`        receiver = the qualifier (declarations and definitions)
Arguments are split at top-level commas (nesting over (), [], {}; comments and literals skipped), so
`f(a(b, c), d[e, f])` has two arguments. Only sites with exactly --arity arguments are touched; the
whitespace around each argument stays where it was, only the argument texts move.

Resolution is textual, not semantic: --receiver REGEX (searched in the receiver text) and --arity are
how you restrict the rewrite to one overload / one class. Always read the dry-run list first; use
--exclude-receiver for receivers that name another class's function of the same name and arity.
"""
import argparse
import os
import re
import sys

EXTS = ('.c', '.cpp', '.h', '.hpp', '.inl', '.cxx')
IDENT = re.compile(r'[A-Za-z_0-9]')


def skip_noncode(text, i):
    """If text[i] starts a comment or literal, return the index just past it; else None."""
    c = text[i]
    if c == '/' and text.startswith('//', i):
        j = text.find('\n', i)
        return len(text) if j < 0 else j
    if c == '/' and text.startswith('/*', i):
        j = text.find('*/', i + 2)
        return len(text) if j < 0 else j + 2
    if c in '"\'':
        j = i + 1
        while j < len(text) and text[j] != c:
            if text[j] == '\\':
                j += 1
            elif text[j] == '\n':
                break
            j += 1
        return j + 1
    return None


def code_mask(text):
    """Per-character flag: True where the character is code (not comment/literal)."""
    mask = [True] * len(text)
    i = 0
    while i < len(text):
        j = skip_noncode(text, i)
        if j is not None:
            for k in range(i, min(j, len(text))):
                mask[k] = False
            i = j
        else:
            i += 1
    return mask


def parse_args(text, open_idx):
    """text[open_idx] == '('. Returns (close_idx, [(start, end), ...]) of the raw argument spans."""
    depth = 0
    spans = []
    start = open_idx + 1
    i = open_idx
    while i < len(text):
        j = skip_noncode(text, i)
        if j is not None:
            i = j
            continue
        c = text[i]
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
            if depth == 0:
                spans.append((start, i))
                return i, spans
        elif c == ',' and depth == 1:
            spans.append((start, i))
            start = i + 1
        i += 1
    return None, spans


def receiver_before(text, idx):
    """The receiver expression before NAME at idx: ('', '') bare, else (op, expr)."""
    j = idx - 1
    while j >= 0 and text[j] in ' \t\r\n':
        j -= 1
    if j >= 1 and text[j - 1:j + 1] == '->':
        op, j = '->', j - 2
    elif j >= 1 and text[j - 1:j + 1] == '::':
        op, j = '::', j - 2
    elif j >= 0 and text[j] == '.':
        op, j = '.', j - 1
    else:
        return '', ''
    end = j + 1
    # walk back over a postfix expression: operands (identifiers, balanced () / [] groups) joined by
    # ., ->, ::; an identifier directly before a group (`a[i]`, `f(x)`) belongs to it. Whitespace is
    # only crossed around an operator, so `if (x` or `void CFeTexDict` stop at the keyword.
    while j >= 0:
        while j >= 0 and text[j] in ' \t\r\n':
            j -= 1
        if j < 0:
            break
        c = text[j]
        if c in ')]':
            close, opn, depth = c, '(' if c == ')' else '[', 0
            while j >= 0:
                if text[j] == close:
                    depth += 1
                elif text[j] == opn:
                    depth -= 1
                    if depth == 0:
                        break
                j -= 1
            j -= 1
            if j >= 0 and (IDENT.match(text[j]) or text[j] in ')]'):
                continue                      # a[i], f(x), a[i][j]
        elif IDENT.match(c):
            while j >= 0 and IDENT.match(text[j]):
                j -= 1
        else:
            break
        start = j + 1
        k = j
        while k >= 0 and text[k] in ' \t\r\n':
            k -= 1
        if k >= 0 and text[k] == '.':
            j = k - 1
        elif k >= 1 and text[k - 1:k + 1] in ('->', '::'):
            j = k - 2
        else:
            j = start - 1
            break
    return op, text[j + 1:end].strip()


def split_ws(s):
    core = s.strip()
    if not core:
        return s, '', ''
    a = s.index(core)
    return s[:a], core, s[a + len(core):]


def rewrite(text, name, arity, order, recv_re, excl_re, path, report, rename=None):
    mask = code_mask(text)
    pat = re.compile(r'(?<![A-Za-z_0-9])' + re.escape(name) + r'\s*\(')
    edits = []
    nsites = 0
    for m in pat.finditer(text):
        if not mask[m.start()]:
            continue
        open_idx = m.end() - 1
        close, spans = parse_args(text, open_idx)
        if close is None or len(spans) != arity:
            continue
        op, recv = receiver_before(text, m.start())
        if recv_re is not None and not recv_re.search(recv):
            continue
        if excl_re is not None and excl_re.search(recv):
            continue
        # order[k] = the old position whose argument text goes to position k (a swap is the identity
        # with two entries exchanged); the whitespace around each position stays put.
        parts = [split_ws(text[s:e]) for s, e in spans]
        if any(not c for _, c, _ in parts):
            continue
        if rename:
            edits.append((m.start(), m.start() + len(name), rename))
        for k, src in enumerate(order):
            if src != k:
                s, e = spans[k]
                edits.append((s, e, parts[k][0] + parts[src][1] + parts[k][2]))
        nsites += 1
        line = text.count('\n', 0, m.start()) + 1
        old = text[m.start():close + 1]
        moved = [k for k, src in enumerate(order) if src != k]
        report.append((path, line, op + recv if recv else '(bare)', ' '.join(old.split()),
                       ', '.join(parts[k][1] for k in moved), ', '.join(parts[order[k]][1] for k in moved)
                       + (f'; {name} -> {rename}' if rename else '')))
    if not edits:
        return text, 0
    edits.sort()
    out, pos = [], 0
    for s, e, r in edits:
        out.append(text[pos:s])
        out.append(r)
        pos = e
    out.append(text[pos:])
    return ''.join(out), nsites


def iter_files(paths):
    for p in paths:
        if os.path.isfile(p):
            yield p
            continue
        for root, _, files in os.walk(p):
            for f in sorted(files):
                if f.endswith(EXTS):
                    yield os.path.join(root, f)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('name', help='function name (unqualified)')
    ap.add_argument('paths', nargs='+', help='files or directories to scan')
    ap.add_argument('--arity', type=int, required=True, help='only sites with exactly this many arguments')
    ap.add_argument('--swap', type=int, nargs=2, default=[0, 1], metavar=('I', 'J'),
                    help='zero-based argument positions to swap (default 0 1)')
    ap.add_argument('--order', type=int, nargs='+', metavar='OLD',
                    help='full reorder instead of --swap: new position k takes old argument OLD[k] '
                         '(e.g. --arity 4 --order 3 0 1 2 moves the last argument first)')
    ap.add_argument('--receiver', help='regex the receiver text must match (use ^$ for bare calls only)')
    ap.add_argument('--exclude-receiver', help='regex of receivers to skip')
    ap.add_argument('--exclude-file', action='append', default=[],
                    help='regex of file paths to skip (repeatable: a path matching any of them is skipped)')
    ap.add_argument('--rename', metavar='NEW',
                    help='also rename NAME to NEW at every matched site (same --receiver/--arity filter; '
                         'use --order 0 1 .. for a rename without a reorder)')
    ap.add_argument('--apply', action='store_true', help='write the files (default: dry run)')
    a = ap.parse_args()
    if a.rename is not None and not re.fullmatch(r'[A-Za-z_][A-Za-z_0-9]*', a.rename):
        ap.error('--rename must be an identifier')
    if a.order:
        if sorted(a.order) != list(range(a.arity)):
            ap.error('--order must be a permutation of 0..arity-1')
        order = a.order
    else:
        order = list(range(a.arity))
        order[a.swap[0]], order[a.swap[1]] = a.swap[1], a.swap[0]
    recv_re = re.compile(a.receiver) if a.receiver else None
    excl_re = re.compile(a.exclude_receiver) if a.exclude_receiver else None
    exf = re.compile('|'.join('(?:%s)' % p for p in a.exclude_file)) if a.exclude_file else None
    total, changed = 0, []
    for path in iter_files(a.paths):
        norm = path.replace('\\', '/')
        if exf is not None and exf.search(norm):
            continue
        with open(path, 'r', encoding='utf-8', errors='surrogateescape', newline='') as f:
            text = f.read()
        report = []
        new, n = rewrite(text, a.name, a.arity, order, recv_re, excl_re, norm, report, a.rename)
        for (p, line, recv, old, ci, cj) in report:
            print(f'{p}:{line}: [{recv}] {old}   ({ci} <-> {cj})')
        if n:
            total += n
            changed.append(norm)
            if a.apply:
                with open(path, 'w', encoding='utf-8', errors='surrogateescape', newline='') as f:
                    f.write(new)
    print(f'{total} sites in {len(changed)} files' + (' (applied)' if a.apply else ' (dry run)'))
    for p in changed:
        print('  ' + p)
    return 0


if __name__ == '__main__':
    sys.exit(main())
