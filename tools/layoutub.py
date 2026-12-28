"""layoutub: source whose meaning depends on how a compiler lays out parameters and locals (batch g5).

A matching source sometimes reads a neighbour through a pointer: `(const CFeIdPair *)&type` to get at the NEXT parameter
(0xCF2E0: the on-screen keyboard's symbols key was not recognised), a local's address kept after its block, an index past an
array's end. The old compiler happened to do the right thing (or the harness could not see that it did not); the PC
compiler need not. This tool finds such code from the syntax tree of a modern compiler (clang-cl, the one that comes
with Visual Studio), built with the PC port's flags (tools/portbuild.py), so types and sizes are exact.

usage: python tools/layoutub.py [tu-substr ..] [--jobs 8] [--all] [--out F] [--port] [--file F.cpp]
  --all    also the weak classes (ADDRPARM, STORE) and compiler-warning rows in EA's online SDK
  --port   also port/src/ overrides in place of their src/ TU (what the exe is really built from)
  --cl     also compile with the PC compiler and list its code generator's warnings (CL:Cnnnn; ~2 min more)
  --file   one file outside src/ (tests)
~35 s for all of src/ without --cl.

Classes (-> build/reports/layoutub.tsv: file, line, function, class, variable, detail)
  CAST      the address of a parameter / local is cast to a pointer to a LARGER type than what is left of the variable
  INDEX     `(&a)[n]`, `(T *)&a + n`, `p = (T *)&a; p[n]` with n behind the variable's end, or n not a constant and `a`
            not an array
  GINDEX    the same on a global: right only if the build puts the game's neighbour behind it. The port does this for
            every global that has its Xbox address (absolute symbols); the detail column says `static` / `no address`
            where the declaration shows none
  SCOPE     the address of a local is assigned to a variable that lives longer than the local's block
  TMPPTR    a pointer / reference is initialised from a temporary that dies at the end of the statement
  RETLOCAL  the address of a local is returned
  STORE     (--all) the address of a local is stored in a member or a global
  ADDRPARM  (--all) the address of a scalar parameter is passed on, and the next parameter has the same type
  WARN:x    clang's own warnings: return-type, uninitialized, sometimes-uninitialized, array-bounds, unsequenced,
            return-stack-address, dangling, ...
A row is a lead: read the code, then the machine code the PC compiler makes (`cl /FAs` with portbuild's flags).
Tests: tools/test_layoutub.py.
"""
import argparse
import concurrent.futures
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import portbuild as pb  # noqa: E402

ROOT = pb.ROOT
pb.XSRC = os.path.join(ROOT, 'build', 'layoutub_xsrc')          # transformed copies: never in the port build's own folder
WARN = ['return-type', 'uninitialized', 'sometimes-uninitialized', 'conditional-uninitialized', 'array-bounds',
        'array-bounds-pointer-arithmetic', 'unsequenced', 'return-stack-address', 'dangling', 'address-of-temporary',
        'uninitialized-const-reference', 'sizeof-pointer-memaccess', 'shift-count-overflow', 'shift-count-negative',
        'division-by-zero', 'infinite-recursion', 'self-assign-field', 'string-compare', 'return-local-addr']
# unset local (certain, possible, pointer), missing return, no return at all, address of a local returned, write past a
# variable, frame register (EBP / EBX) changed by asm, a value left in EAX by asm without a return
CL_CODES = (4700, 4701, 4703, 4715, 4716, 4172, 4789, 4731, 4740, 4035)
LOC = r'(?:(?:<[^<>]*>|[A-Za-z]:[^:<>]*):\d+:\d+|line:\d+:\d+|col:\d+|<invalid sloc>)'
NODE_RE = re.compile(r'^([ |`-]*)([A-Za-z]\w*)(?: 0x[0-9a-f]+)?')
HEAD_RE = re.compile(r'(?: (?:prev|parent) 0x[0-9a-f]+)* <(%s)(?:, (%s))?>(?: (%s))?' % (LOC, LOC, LOC))
TYPE_RE = re.compile(r"'([^']*)'(?::'([^']*)')?")
SCALAR = {'bool': 1, 'char': 1, 'signed char': 1, 'unsigned char': 1, 'short': 2, 'unsigned short': 2, 'wchar_t': 2,
          'int': 4, 'unsigned int': 4, 'long': 4, 'unsigned long': 4, 'float': 4, 'double': 8, 'long long': 8,
          'unsigned long long': 8, '__int64': 8, 'unsigned __int64': 8, 'long double': 8, '__m128': 16, '__m64': 8,
          'void': 1}
CASTS = ('CStyleCastExpr', 'ImplicitCastExpr', 'CXXReinterpretCastExpr', 'CXXStaticCastExpr', 'CXXConstCastExpr',
         'ParenExpr', 'CXXFunctionalCastExpr')
FUNCS = ('FunctionDecl', 'CXXMethodDecl', 'CXXConstructorDecl', 'CXXDestructorDecl', 'CXXConversionDecl')


class Node:
    __slots__ = ('kind', 'addr', 'type', 'rest', 'file', 'line', 'kids', 'depth')

    def __init__(self, kind, addr, typ, rest, file, line, depth):
        self.kind, self.addr, self.type, self.rest = kind, addr, typ, rest
        self.file, self.line, self.kids, self.depth = file, line, [], depth


def layouts(lines):
    """({record name: size}, index of the first AST line) from the -fdump-record-layouts text in front of the tree."""
    out, name = {}, None
    for i, l in enumerate(lines):
        if l.startswith('TranslationUnitDecl'):
            return out, i
        if name is None:
            m = re.match(r'\s*0 \| (?:struct|class|union) (.*?)(?: \(empty\))?$', l)
            if m:
                name = m.group(1)
        else:
            m = re.search(r'\[sizeof=(\d+)', l)
            if m:
                out[name] = int(m.group(1))
                name = None
        if l.startswith('*** Dumping'):
            name = None
    return out, len(lines)


def sizeof(t, recs):
    """Size of a type as clang prints it, or None."""
    t = re.sub(r'\b(const|volatile|struct|class|union|enum|__unaligned|__restrict)\b', ' ', t)
    t = ' '.join(t.split())
    m = re.match(r'^(.*?)((?:\[\d+\])+)$', t)
    if m:
        s = sizeof(m.group(1), recs)
        for d in re.findall(r'\[(\d+)\]', m.group(2)):
            s = None if s is None else s * int(d)
        return s
    if t.endswith('*') or '(*' in t:
        return 4
    if t in SCALAR:
        return SCALAR[t]
    if '__vector_size__' in t:
        return 16
    return recs.get(t)


def pointee(t):
    t = t.strip()
    t = re.sub(r'\*\s*(const|volatile|__restrict)$', '*', t)
    return t[:-1].strip() if t.endswith('*') else None


def parse(lines, start, keep):
    """Yield (function node with its subtree) for every function defined in a file keep() accepts."""
    file, line = '', 0
    stack, cur, cur_depth = [], None, None
    for l in lines[start:]:
        m = NODE_RE.match(l)
        if not m:
            continue
        depth = len(m.group(1)) // 2
        kind = m.group(2)
        pos = m.end()
        first = None
        if '<' in l:
            h = HEAD_RE.match(l, pos)
            if h:
                pos = h.end()
                for g in h.groups():
                    if not g:
                        continue
                    if g.startswith('col:') or g.startswith('<invalid'):
                        pass
                    elif g.startswith('line:'):
                        line = int(g.split(':')[1])
                    else:
                        file, ln, _ = g.rsplit(':', 2)
                        line = int(ln)
                    if first is None:
                        first = (file, line)
        if cur is not None and depth <= cur_depth:
            yield cur
            cur = None
        if cur is None:
            if kind not in FUNCS:
                continue
            f = first or (file, line)
            if not keep(f[0]):
                continue
            cur_depth = depth
            stack = []
        rest = l[pos:]
        t = TYPE_RE.search(rest)
        a = re.search(r'0x[0-9a-f]+', l[:m.end()])
        f = first or (file, line)
        n = Node(kind, a.group(0) if a else '', (t.group(2) or t.group(1)) if t else '', rest, f[0], f[1], depth)
        if cur is None:
            cur = n
        while stack and stack[-1].depth >= depth:
            stack.pop()
        if stack:
            stack[-1].kids.append(n)
        stack.append(n)
    if cur is not None:
        yield cur


def strip(n):
    while n.kind in CASTS and n.kids:
        n = n.kids[-1]
    return n


def intconst(n):
    n = strip(n)
    if n.kind == 'IntegerLiteral':
        return int(n.rest.split()[-1])
    if n.kind == 'UnaryOperator' and "prefix '-'" in n.rest and n.kids:
        v = intconst(n.kids[0])
        return None if v is None else -v
    return None


class Scan:
    def __init__(self, func, recs, rows):
        self.func, self.recs, self.rows = func, recs, rows
        m = re.search(r"(\S+) '", func.rest)
        self.name = m.group(1) if m else '?'
        self.locals = {}        # decl address -> (name, type, block depth, block node id chain)
        self.params = []
        self.ptrs = {}          # pointer variable -> (root description, bytes left)
        self.seen = set()

    def add(self, n, cls, var, detail):
        key = (n.line, cls, var, detail)
        if key not in self.seen:
            self.seen.add(key)
            self.rows.append((n.file, n.line, self.name, cls, var, detail))

    def roots(self, n):
        """[(kind, name, type, bytes left from the address, scope chain)] of the objects an address expression points
        into: kind local / param / global / temp. Empty when it is not the address of a known variable."""
        while n.kind in CASTS and n.kids:
            if 'LValueToRValue' in n.rest:
                v = n.kids[-1]
                while v.kind == 'ParenExpr' and v.kids:
                    v = v.kids[-1]
                if v.kind == 'DeclRefExpr':
                    a = self.ref(v)
                    if a in self.ptrs:
                        return [self.ptrs[a]]
                return []
            if 'ArrayToPointerDecay' in n.rest:
                return self.lvalue(n.kids[-1])
            n = n.kids[-1]
        if n.kind == 'UnaryOperator' and "prefix '&'" in n.rest and n.kids:
            return self.lvalue(n.kids[0])
        if n.kind == 'ConditionalOperator' and len(n.kids) == 3:
            return self.roots(n.kids[1]) + self.roots(n.kids[2])
        if n.kind == 'BinaryOperator' and re.search(r"'[+-]'$", n.rest) and len(n.kids) == 2:
            r = self.roots(n.kids[0])
            c = intconst(n.kids[1])
            s = sizeof(pointee(n.type) or '', self.recs)
            if not r or c is None or s is None:
                return []
            c = -c if n.rest.endswith("'-'") else c
            return [(k, nm, t, None if left is None else left - c * s, sc) for k, nm, t, left, sc in r]
        return []

    @staticmethod
    def ref(n):
        m = re.search(r'(?:Var|ParmVar) (0x[0-9a-f]+)', n.rest)
        return m.group(1) if m else None

    def lvalue(self, n):
        while n.kind == 'ParenExpr' or (n.kind in CASTS and n.kids and 'NoOp' in n.rest):
            n = n.kids[-1]
        if n.kind == 'DeclRefExpr':
            a = self.ref(n)
            if not a:
                return []
            m = re.search(r"(?:Var|ParmVar) 0x[0-9a-f]+ '([^']*)' '([^']*)'(?::'([^']*)')?", n.rest)
            name, typ = (m.group(1), m.group(3) or m.group(2)) if m else ('?', n.type)
            if typ.endswith('&'):
                return []
            size = sizeof(n.type, self.recs)
            if a in self.locals:
                k, nm, t, scope = self.locals[a]
                return [(k, nm, t, size, scope)]
            return [('global', name, typ, size, ())]
        if n.kind == 'MemberExpr' and n.kids:
            if '->' in n.rest:
                return []
            r = self.lvalue(n.kids[0])
            # the offset of the member is not in the tree: the whole object is the bound (no false alarm inside it)
            return [(k, nm + '.', t, left, sc) for k, nm, t, left, sc in r]
        if n.kind == 'ArraySubscriptExpr' and len(n.kids) == 2:
            r = self.roots(n.kids[0])
            c, s = intconst(n.kids[1]), sizeof(n.type, self.recs)
            if c is None or s is None:
                return r
            return [(k, nm, t, None if left is None else left - c * s, sc) for k, nm, t, left, sc in r]
        if n.kind == 'MaterializeTemporaryExpr':
            return [('temp', '<temporary>', n.type, sizeof(n.type, self.recs), ('temp',))]
        if n.kind in ('CXXTemporaryObjectExpr', 'CXXConstructExpr', 'CXXBindTemporaryExpr'):
            return [('temp', '<temporary>', n.type, sizeof(n.type, self.recs), ('temp',))]
        if n.kind in ('CallExpr', 'CXXOperatorCallExpr', 'CXXMemberCallExpr') and 'lvalue' not in n.rest:
            return [('temp', '<call result>', n.type, sizeof(n.type, self.recs), ('temp',))]
        return []

    def cls(self, k, local):
        return {'global': 'G' + local, 'temp': local}.get(k, local)

    def check_access(self, n, base, index):
        """base[index] / base + index with an element size."""
        for k, nm, t, left, _ in self.roots(base):
            if left is None:
                continue
            s = sizeof(n.type if n.kind == 'ArraySubscriptExpr' else pointee(n.type) or '', self.recs)
            c = intconst(index)
            if s is None:
                continue
            if c is None:
                if '[' in t or nm.endswith('.') or left > s:
                    continue            # a table or an object with several elements: not decidable here
                self.add(n, self.cls(k, 'INDEX'), nm, '%s indexed by a variable, element %d, %d bytes left' % (t, s, left))
            elif c * s + (s if n.kind == 'ArraySubscriptExpr' else 0) > left or c < 0:
                self.add(n, self.cls(k, 'INDEX'), nm, '%s[%d], element %d, %d bytes left' % (t, c, s, left))

    def walk(self, n, scope):
        k = n.kind
        if k in ('CompoundStmt', 'ForStmt', 'IfStmt', 'WhileStmt', 'CXXCatchStmt'):
            scope = scope + (id(n),)
        elif k == 'ParmVarDecl' and n.depth == self.func.depth + 1:
            m = re.search(r"(\w+) '", n.rest)
            if m:
                self.locals[n.addr] = ('param', m.group(1), n.type, scope)
                self.params.append((n.addr, m.group(1), n.type))
        elif k == 'VarDecl':
            m = re.search(r"(\w+) '", n.rest)
            if not re.search(r'\bstatic\b|\bextern\b', n.rest.split("'")[-1]) and m:
                self.locals[n.addr] = ('local', m.group(1), n.type, scope)
            if n.kids and 'conv_pin_' not in n.rest:
                init = n.kids[-1]
                self.bind(n, n.addr, m.group(1) if m else '?', n.type, scope, init, decl=True)
        elif k == 'BinaryOperator' and n.rest.endswith("'='") and len(n.kids) == 2 and n.type.endswith('*'):
            lhs = n.kids[0]
            while lhs.kind == 'ParenExpr':
                lhs = lhs.kids[0]
            a = self.ref(lhs) if lhs.kind == 'DeclRefExpr' else None
            if a in self.locals:
                self.bind(n, a, self.locals[a][1], n.type, self.locals[a][3], n.kids[1])
            else:
                for r in self.roots(n.kids[1]):
                    if r[0] in ('local', 'param', 'temp'):
                        self.add(n, 'STORE', r[1], 'address stored in %s' % (lhs.rest.split("'")[-2] if a else 'a member'))
        elif k == 'ReturnStmt' and n.kids and ('*' in n.kids[0].type or 'lvalue' in n.kids[0].rest):
            e = n.kids[0]
            if '*' in e.type:
                for r in self.roots(e):
                    if r[0] in ('local', 'param', 'temp'):
                        self.add(n, 'RETLOCAL', r[1], r[2])
        if k in ('CStyleCastExpr', 'CXXReinterpretCastExpr'):
            p = pointee(n.type)
            s = sizeof(p, self.recs) if p and p != 'void' else None
            if s and 'conv_pin' not in n.rest:
                for rk, nm, t, left, _ in self.roots(n.kids[-1]) if n.kids else []:
                    if left is not None and s > left:
                        self.add(n, self.cls(rk, 'CAST'), nm, '%s, %d bytes left, read as %s (%d)' % (t, left, p, s))
        elif k == 'ArraySubscriptExpr' and len(n.kids) == 2:
            self.check_access(n, n.kids[0], n.kids[1])
        elif k == 'BinaryOperator' and re.search(r"'[+]'$", n.rest) and n.type.endswith('*') and len(n.kids) == 2:
            self.check_access(n, n.kids[0], n.kids[1])
        elif k in ('CallExpr', 'CXXMemberCallExpr'):
            for a in n.kids[1:]:
                for r in self.roots(a) if a.type.endswith('*') else []:
                    if r[0] != 'param' or r[1].endswith('.'):
                        continue
                    i = [p[1] for p in self.params].index(r[1]) if r[1] in [p[1] for p in self.params] else -1
                    if 0 <= i < len(self.params) - 1 and self.params[i + 1][2] == r[2] and not r[2].endswith('*'):
                        self.add(n, 'ADDRPARM', r[1], '%s, next parameter %s' % (r[2], self.params[i + 1][1]))
        dead = k == 'IfStmt' and n.kids and strip(n.kids[0]).kind == 'IntegerLiteral' and intconst(n.kids[0]) == 0
        if not dead:
            for c in n.kids:
                self.walk(c, scope)

    def bind(self, n, addr, name, typ, scope, init, decl=False):
        """A pointer variable takes the value of `init`."""
        if typ.endswith('&') and decl:
            # a reference to the result of a call that got a temporary
            c = init
            while c.kind in CASTS + ('ExprWithCleanups',) and c.kids:
                c = c.kids[-1]
            if c.kind in ('CallExpr', 'CXXMemberCallExpr', 'CXXOperatorCallExpr') and 'lvalue' in c.rest:
                for a in c.kids[1:]:
                    while a.kind in CASTS and a.kids:
                        a = a.kids[-1]
                    if a.kind == 'MaterializeTemporaryExpr':
                        self.add(n, 'TMPPTR', name, 'reference from a call with a temporary argument (%s)' % a.type)
            return
        if not typ.endswith('*'):
            return
        if init.kind == 'ExprWithCleanups' and init.kids:
            init = init.kids[-1]
        rs = self.roots(init)
        for k, nm, t, left, sc in rs:
            if k == 'temp':
                self.add(n, 'TMPPTR', name, 'pointer to %s %s' % (nm, t))
            elif k in ('local', 'param') and sc[:len(scope)] == scope and len(sc) > max(len(scope), 1):
                self.add(n, 'SCOPE', nm, '%s declared in an inner block, pointer %s lives on' % (t, name))
        if decl and len(rs) == 1:
            self.ptrs[addr] = rs[0]
        else:
            self.ptrs.pop(addr, None)


def scan_file(src, extra, env, clang, base):
    """Rows of one TU: (file, line, function, class, variable, detail)."""
    cmd = [clang, '-m32', '-fms-compatibility', '-fms-extensions', *[f for f in pb.FLAGS if f != '/W0'],
           '-Wno-everything', *['-W' + w for w in WARN], *pb.SRC_DEFINES, *extra, '-fsyntax-only', '-Xclang',
           '-fdump-record-layouts-complete', '-Xclang', '-ast-dump', '-fno-color-diagnostics', '-ferror-limit=0', src]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=200)
    lines = r.stdout.splitlines()
    recs, start = layouts(lines)
    base = os.path.normcase(os.path.abspath(base))

    def keep(f):
        f = os.path.normcase(os.path.abspath(f)) if f else ''
        return f.startswith(base) and os.sep + 'sdk' + os.sep not in f

    rows = []
    for fn in parse(lines, start, keep):
        if any(c.kind == 'CompoundStmt' for c in fn.kids):
            Scan(fn, recs, rows).walk(fn, ())
    errors = 0
    for l in r.stderr.splitlines():
        m = re.match(r'(.*?)\((\d+)(?:,\d+)?\) ?: *(warning|error): (.*?)(?: \[-W([\w-]+).*\])?$', l)
        if m and m.group(3) == 'error':
            errors += 1
            rows.append((m.group(1), int(m.group(2)), '', 'ERROR', '', m.group(4)))
        elif m and keep(m.group(1)):
            rows.append((m.group(1), int(m.group(2)), '', 'WARN:' + (m.group(5) or ''), '', m.group(4)))
    if start >= len(lines):
        rows.append((src, 0, '', 'ERROR', '', 'no syntax tree: ' + (r.stderr.strip().splitlines() or ['?'])[-1][:200]))
    return rows


def cl_rows(rel, src, extra, env, cl):
    """Warnings of the PC compiler's code generator (only it sees them, after inlining): unset locals, an address of a
    local returned, a write past a variable, a missing return, asm that changes the frame register."""
    obj = os.path.join(pb.XSRC, 'cl', rel[:-4].replace('/', '__') + '.obj')
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    cmd = [cl, *[f for f in pb.FLAGS if f != '/W0'], '/W1', *['/w1%d' % c for c in CL_CODES], *pb.SRC_DEFINES, *extra,
           src, '/Fo' + obj]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors='replace', timeout=200)
    if os.path.exists(obj):
        os.remove(obj)
    rows = []
    for l in (r.stdout + r.stderr).splitlines():
        m = re.match(r'(.*?)\((\d+)\) ?: warning C(\d+): (.*)', l)
        if m and int(m.group(3)) in CL_CODES:
            rows.append((m.group(1), int(m.group(2)), '', 'CL:C' + m.group(3), '', m.group(4)))
    if r.returncode:
        rows.append((src, 0, '', 'ERROR', '', 'cl exit code %d' % r.returncode))
    return rows


def one(job):
    rel, src, env, clang, cl = job
    path, extra = pb.transformed(src, rel)
    try:
        rows = scan_file(path, extra, env, clang, ROOT) + (cl_rows(rel, path, extra, env, cl) if cl else [])
    except subprocess.TimeoutExpired:
        rows = [(src, 0, '', 'ERROR', '', 'timeout')]
    out = []
    for f, *r in rows:
        f = os.path.relpath(f, ROOT).replace('\\', '/') if os.path.isabs(f) else f.replace('\\', '/')
        out.append((f, *r))
    return rel, out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('filters', nargs='*')
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--port', action='store_true')
    ap.add_argument('--cl', action='store_true')
    ap.add_argument('--file')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'reports', 'layoutub.tsv'))
    a = ap.parse_args(argv)
    env, cl, clang = pb.find_vs()
    cl = cl if a.cl else None
    if a.file:
        jobs = [(os.path.basename(a.file), os.path.abspath(a.file), env, clang, cl)]
    else:
        jobs = []
        for rel in pb.tus([f.replace('\\', '/') for f in a.filters]):
            ov = os.path.join(ROOT, 'port', 'src', rel)
            src = os.path.join(ROOT, 'src', rel)
            if a.port and os.path.exists(ov) and 'PORT_ORIGINAL_TU' not in open(ov, encoding='utf-8').read():
                src = ov
            jobs.append((rel, src, env, clang, cl))
    rows = set()
    with concurrent.futures.ProcessPoolExecutor(min(a.jobs, len(jobs) or 1)) as ex:
        for rel, r in ex.map(one, jobs):
            rows.update(r)
    if not a.all:
        rows = {r for r in rows if r[3] not in ('STORE', 'ADDRPARM')
                and not (r[3].startswith('WARN') and '/eaonline/' in r[0])}
    rows = sorted(rows)
    with open(a.out, 'w', encoding='utf-8') as f:
        f.write('file\tline\tfunction\tclass\tvariable\tdetail\n')
        f.writelines('\t'.join(map(str, r)) + '\n' for r in rows)
    count = {}
    for r in rows:
        count[r[3]] = count.get(r[3], 0) + 1
    for r in rows if len(rows) <= 60 else []:
        print('%s:%d %s %s %s: %s' % r)
    print('%d TUs, %d rows %s -> %s' % (len(jobs), len(rows), count, a.out))
    return rows


if __name__ == '__main__':
    main()
