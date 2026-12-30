"""(c1) FUNCTION annotations that bind to a helper instead of the annotated function. No compile.

usage: python tools/annbind.py [paths..] [--no-lowprio] [-v]       (default path: src/; exit 1 on any hit)

Tools that bind a `// FUNCTION: 0x..` annotation to "the next definition" (tuscore.py, callsiteaudit.py annotated())
mis-bind it when a `static __forceinline` / `static inline` helper sits between the annotation and the function
(docs/RULES.md esc695/w7a: helpers go above the annotation; 0xCF2E0 is the model). A hit is an annotation whose next
definition (comments, blank lines and preprocessor lines skipped) is a static / inline / __forceinline / template helper
that is not the annotated function:
  - the annotation carries a mangled name `?Name@Class@@..`: the helper's last name component differs from Name
    (constructors `??0X@@`, destructors `??1X@@` and operators `??4..` are compared as X, ~X, operator*);
  - otherwise the helper's name is compared with config/symbols.csv's name for the VA (last component); when that
    agrees the definition IS the function. When it does not (or the VA has no name), the annotation is flagged only if
    another function definition follows the helper before the next annotation (so the helper cannot be the function).
An annotated `inline` member function that is the function itself (nothing after it before the next annotation, or the
symbols.csv/mangled name agrees) is not a hit.  Tests: tools/test_annbind.py.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ANN = re.compile(r'//[ \t]*FUNCTION:[ \t]*0x([0-9A-Fa-f]+)[ \t]*([^\n]*)')
SCOPE_KW = ('struct', 'class', 'union', 'enum', 'namespace', 'typedef', 'using', 'extern "C"')
MACRO_CALL = re.compile(r'\b[A-Z][A-Z0-9_]*\s*$')
NAME_RE = re.compile(r'((?:[A-Za-z_]\w*(?:<[^<>]*>)?::)*(?:~?[A-Za-z_]\w*|operator\s*(?:\(\)|\[\]|[^\s(]+)))\s*\(')


def strip(text):
    """Comments, string/char literals' contents and preprocessor lines blanked; offsets and newlines preserved."""
    out = list(text)
    n = len(text)
    i = 0
    line_start = True
    while i < n:
        c = text[i]
        if c == '\n':
            line_start = True
            i += 1
            continue
        if c in ' \t' and line_start:
            i += 1
            continue
        if line_start and c == '#':
            j = i
            while j < n:
                if text[j] == '\n' and (j == 0 or text[j - 1] != '\\'):
                    break
                if text[j] != '\n':
                    out[j] = ' '
                j += 1
            i = j
            continue
        line_start = False
        if text.startswith('//', i):
            j = i
            while j < n and text[j] != '\n':
                out[j] = ' '
                j += 1
            i = j
        elif text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if text[k] != '\n':
                    out[k] = ' '
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and text[j] != c and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            for k in range(i + 1, min(j, n)):
                out[k] = ' '
            i = j + 1
        else:
            i += 1
    return ''.join(out)


def items(s):
    """Top-level statements of stripped text: [(start, header_end, name, prefix, is_def)] for function definitions only."""
    res = []
    n = len(s)
    i = 0
    while i < n:
        while i < n and s[i] in ' \t\r\n}':
            i += 1
        if i >= n:
            break
        start = i
        depth = 0
        j = i
        term = ''
        while j < n:
            c = s[j]
            if c == '(':
                if depth == 0:
                    open1 = j
                depth += 1
            elif c == ')':
                depth -= 1
                if depth == 0 and MACRO_CALL.search(s[start:open1]):
                    # `MACRO(args)` alone on its line (HEADER_INLINE(..), ALIGN_NEED(..)): a statement of its own
                    k = j + 1
                    while k < n and s[k] in ' \t\r':
                        k += 1
                    if k < n and s[k] == '\n':
                        q = k
                        while q < n and s[q] in ' \t\r\n':
                            q += 1
                        if q >= n or s[q] != '{':
                            term = 'M'
                            break
            elif depth <= 0 and c in ';{':
                term = c
                break
            j += 1
        header = s[start:j]
        h = re.sub(r'__declspec\s*\([^)]*\)', ' ', header)
        h = re.sub(r'__attribute__\s*\(\([^)]*\)\)', ' ', h).strip()
        if term == 'M':
            # HEADER_INLINE(CVec4 LerpCall(..)): the macro defines the function in the parens (not a helper)
            m = NAME_RE.search(s[open1 + 1:j])
            if m:
                res.append((start, j, m.group(1), '', True))
            i = j + 1
        elif term == '{':
            skip_scope = re.match(r'(?:' + '|'.join(re.escape(k) for k in SCOPE_KW) + r')\b', h) is not None
            if h.startswith('template'):
                skip_scope = False
            m = NAME_RE.search(h) if not skip_scope else None
            # a brace after `=` is an initialiser, not a body
            brace = j
            d = 0
            k = brace
            while k < n:
                if s[k] == '{':
                    d += 1
                elif s[k] == '}':
                    d -= 1
                    if d == 0:
                        break
                k += 1
            if skip_scope and re.match(r'(?:namespace|extern)\b', h):
                i = j + 1          # descend into the scope
                continue
            if m and '=' not in h[:m.start()]:
                prefix = h[:m.start()]
                res.append((start, j, m.group(1), prefix, True))
            i = k + 1
        else:
            i = j + 1
    return res


def expected_name(deco):
    """Last name component the mangled annotation names, or None (no mangled name / unknown form)."""
    m = re.match(r'\?(\?[0-9A-Za-z_]|)([^@?][^@]*|)@(?:([^@]+)@)?', deco)
    if not m:
        return None
    sp, name, cls = m.group(1), m.group(2), m.group(3)
    if sp == '?0':
        return cls and cls
    if sp == '?1':
        return cls and '~' + cls
    if sp:
        return 'operator'
    return name


def same_name(def_name, want):
    last = def_name.split('::')[-1]
    if want == 'operator':
        return last.startswith('operator')
    return last == want


def is_helper(prefix):
    return re.search(r'\b(static|inline|__forceinline|template)\b', prefix) is not None


def line_of(text, off):
    return text.count('\n', 0, off) + 1


def scan_text(text, names=None):
    """[(line, va, helper_name, why, func_name_or_'')] for one source text; names = {va: symbols.csv name}."""
    names = names or {}
    s = strip(text)
    its = items(s)
    anns = [(m.start(), int(m.group(1), 16), m.group(2).strip()) for m in ANN.finditer(text)]
    hits = []
    for ai, (off, va, rest) in enumerate(anns):
        nxt_ann = anns[ai + 1][0] if ai + 1 < len(anns) else len(text) + 1
        later = [it for it in its if it[0] >= off and it[0] < nxt_ann]
        if not later:
            continue
        first = later[0]
        if not is_helper(first[3]):
            continue
        deco = re.match(r'\?\S+', rest)
        want = expected_name(deco.group(0)) if deco else None
        if want is not None:
            if same_name(first[2], want):
                continue
            why = 'mangled name wants %s' % want
        else:
            cname = names.get(va)
            if cname and same_name(first[2], cname.split('::')[-1]):
                continue
            if len(later) < 2:
                continue
            why = 'another definition follows'
        rest_defs = [it for it in later[1:] if not is_helper(it[3])]
        func = rest_defs[0][2] if rest_defs else (later[1][2] if len(later) > 1 else '')
        hits.append((line_of(text, first[0]), va, first[2], why, func, line_of(text, off)))
    return hits


def load_names():
    p = os.path.join(ROOT, 'config', 'symbols.csv')
    out = {}
    if not os.path.exists(p):
        return out
    for ln in open(p, encoding='utf-8', errors='replace'):
        f = ln.rstrip('\n').split(',')
        if len(f) > 3 and f[0].lower().startswith('0x') and f[2] in ('func', 'function'):
            try:
                out[int(f[0], 16)] = f[1]
            except ValueError:
                pass
    return out


def lowprio():
    p = os.path.join(ROOT, 'build', 'lowprio_tus.txt')
    if not os.path.exists(p):
        return set()
    return {os.path.normpath(l.strip()) for l in open(p) if l.strip()}


def main(argv):
    paths = [a for a in argv if not a.startswith('-')]
    skip_low = '--no-lowprio' in argv
    verbose = '-v' in argv
    if not paths:
        paths = [os.path.join(ROOT, 'src')]
    files = []
    for p in paths:
        if os.path.isdir(p):
            for dp, _dn, fn in os.walk(p):
                files += [os.path.join(dp, f) for f in fn if f.endswith('.cpp') and '_variant_' not in f]
        else:
            files.append(p)
    names = load_names()
    low = lowprio()
    nhit = 0
    for f in sorted(files):
        rel = os.path.normpath(os.path.relpath(f, ROOT))
        is_low = rel in low
        if is_low and skip_low:
            continue
        text = open(f, encoding='utf-8', errors='replace').read()
        for line, va, helper, why, func, aline in scan_text(text, names):
            nhit += 1
            print('%s:%d: 0x%08X annotation (line %d) binds to helper %s (%s)%s%s' % (
                rel.replace('\\', '/'), line, va, aline, helper, why,
                (' ; function %s follows' % func) if func else '', ' [lowprio]' if is_low else ''))
    if verbose or nhit:
        print('%d annotation(s) bound to a helper' % nhit)
    return 1 if nhit else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
