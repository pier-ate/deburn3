"""Parse Metrowerks CodeWarrior (PS2 / MIPS) linker maps into CSVs.

Platform-neutral where cheap: the text-map parser handles any CodeWarrior "Link map of ..." file
(call tree, section listings, unreferenced-symbol list), and the demangler covers the
GCC 2.9x / CodeWarrior "-abi gcc" mangling (Foo__3BarFi).  The binary map format (version 1)
is the fixed-record dump some Criterion build scripts produced; see docs/research/ps2-map.md.

Usage:
  python tools/ps2map.py                         # parse build/DNAT_200.MAP (+ the binary maps) -> build/ps2/
  python tools/ps2map.py --map X.MAP --out DIR   # any text map
  python tools/ps2map.py --binary A.MAP B.MAP    # binary maps to compare against the text map
  python tools/ps2map.py --demangle Update__27CGtInputDevicePS2DualShock2Fv

Outputs (in --out):
  symbols.csv      every section record of the text map (name, demangled, class, method, params,
                   file, section, address, size, link-order index, is_game)
  files.csv        per object file: link index, function count, code bytes, data bytes,
                   classes, vtables, ordered function list
  vtables.csv      __vt symbols: class, file, address, size, slots ((size-8)/4: GCC 2.9x layout)
  calltree.csv     parent -> child edges of the linker's first-reference tree (mangled + demangled)
  unreferenced.csv dead-stripped symbols (name, demangled, file)
  binmap_<NAME>.csv  records of each binary map (address, size, name, file)
  builds.csv       per game function: presence/size in each of the four builds
"""
import argparse
import collections
import csv
import os
import re
import struct
import sys

# ----------------------------------------------------------------------------------------------
# GCC 2.9x / CodeWarrior demangler (best effort; returns None when it cannot parse)
# ----------------------------------------------------------------------------------------------

_BUILTIN = {
    'v': 'void', 'c': 'char', 's': 'short', 'i': 'int', 'l': 'long', 'x': 'long long',
    'f': 'float', 'd': 'double', 'r': 'long double', 'b': 'bool', 'w': 'wchar_t', 'e': '...',
}
_OPS = {
    'nw': 'operator new', 'dl': 'operator delete', 'vn': 'operator new[]', 'vd': 'operator delete[]',
    'as': 'operator =', 'eq': 'operator ==', 'ne': 'operator !=', 'lt': 'operator <',
    'gt': 'operator >', 'le': 'operator <=', 'ge': 'operator >=', 'pl': 'operator +',
    'mi': 'operator -', 'ml': 'operator *', 'dv': 'operator /', 'md': 'operator %',
    'apl': 'operator +=', 'ami': 'operator -=', 'amu': 'operator *=', 'adv': 'operator /=',
    'amd': 'operator %=', 'aad': 'operator &=', 'aor': 'operator |=', 'aer': 'operator ^=',
    'als': 'operator <<=', 'ars': 'operator >>=',
    'ad': 'operator &', 'or': 'operator |', 'er': 'operator ^', 'aa': 'operator &&',
    'oo': 'operator ||', 'nt': 'operator !', 'co': 'operator ~', 'ls': 'operator <<',
    'rs': 'operator >>', 'pp': 'operator ++', 'mm': 'operator --', 'vc': 'operator []',
    'cl': 'operator ()', 'rf': 'operator ->', 'rm': 'operator ->*', 'cm': 'operator ,',
}


class _Dm:
    def __init__(self, s):
        self.s, self.p, self.types = s, 0, []

    def peek(self):
        return self.s[self.p] if self.p < len(self.s) else ''

    def num(self):
        m = re.match(r'\d+', self.s[self.p:])
        if not m:
            raise ValueError('num')
        self.p += len(m.group())
        return int(m.group())

    def name(self):
        n = self.num()
        r = self.s[self.p:self.p + n]
        if len(r) != n:
            raise ValueError('name')
        self.p += n
        if r.startswith('t') is False and '<' in r:
            return r
        return r

    def qual(self):
        """Q<n><names> or <len><name> (possibly template t...)."""
        c = self.peek()
        if c == 'Q':
            self.p += 1
            if self.peek() == '_':
                self.p += 1
                n = self.num()
                if self.peek() == '_':
                    self.p += 1
            else:
                n = int(self.s[self.p]); self.p += 1
            parts = [self.qual_one() for _ in range(n)]
            return '::'.join(parts)
        return self.qual_one()

    def qual_one(self):
        if self.peek() == 't':
            self.p += 1
            base = self.name()
            nargs = self.num()
            args = []
            for _ in range(nargs):
                if self.peek() == 'Z':
                    self.p += 1
                    args.append(self.type())
                else:
                    t = self.type()
                    # literal value follows for non-type params
                    m = re.match(r'm?\d+', self.s[self.p:])
                    if m:
                        self.p += len(m.group())
                        args.append(m.group().replace('m', '-'))
                    else:
                        args.append(t)
            return '%s<%s>' % (base, ','.join(args))
        return self.name()

    def type(self):
        start = self.p
        t = self._type()
        self.types.append(t)
        return t

    def _type(self):
        c = self.peek()
        mods = []
        while c in ('C', 'V', 'U', 'S'):
            self.p += 1
            mods.append({'C': 'const', 'V': 'volatile', 'U': 'unsigned', 'S': 'signed'}[c])
            c = self.peek()
        if c == 'P' or c == 'R':
            self.p += 1
            inner = self._type()
            r = inner + ('*' if c == 'P' else '&')
            if inner.endswith(')') and '(*)' not in inner and c == 'P' and inner.startswith('__FN'):
                r = inner
        elif c in _BUILTIN:
            self.p += 1
            r = _BUILTIN[c]
        elif c.isdigit() or c == 'Q' or c == 't':
            r = self.qual()
        elif c == 'T':
            self.p += 1
            idx = int(self.s[self.p]); self.p += 1
            r = self.types[idx] if idx < len(self.types) else '?'
        elif c == 'F':
            self.p += 1
            args = self.params(stop='_')
            self.p += 1  # '_'
            ret = self._type()
            return '%s (*)(%s)' % (ret, ','.join(args)) if not mods else '%s (*)(%s)' % (ret, ','.join(args))
        elif c == 'A':
            self.p += 1
            n = self.num()
            if self.peek() == '_':
                self.p += 1
            inner = self._type()
            r = '%s[%d]' % (inner, n)
        elif c == 'M':
            self.p += 1
            cls = self.qual()
            inner = self._type()
            r = '%s %s::*' % (inner, cls)
        else:
            raise ValueError('type %r at %d' % (c, self.p))
        if 'unsigned' in mods:
            r = 'unsigned ' + r
        if 'signed' in mods:
            r = 'signed ' + r
        if 'const' in mods:
            r = 'const ' + r
        if 'volatile' in mods:
            r = 'volatile ' + r
        # pointer-to-function cleanup: "ret (*)(args)*" -> "ret (*)(args)"
        r = r.replace('(*)(', '(*)(')
        return r

    def params(self, stop=None):
        out = []
        while self.p < len(self.s) and self.peek() != stop:
            c = self.peek()
            if c == 'N':  # N<count><index>  (repeat)
                self.p += 1
                if self.peek() == '_':
                    self.p += 1; cnt = self.num(); self.p += 1
                else:
                    cnt = int(self.s[self.p]); self.p += 1
                idx = int(self.s[self.p]); self.p += 1
                if self.peek() == '_' and stop != '_':
                    self.p += 1
                t = self.types[idx] if idx < len(self.types) else '?'
                for _ in range(cnt):
                    out.append(t); self.types.append(t)
            else:
                out.append(self.type())
        return out


def _fixfp(t):
    # "void (*)(int)*" from P before F: collapse the extra pointer.
    return t.replace(')*', ')')


def demangle(sym):
    """Return (demangled, class, method, params) or None. params is a list of strings."""
    s = sym
    if s.startswith('__vt__'):
        try:
            d = _Dm(s[6:]); cls = d.qual()
            return ('%s::__vt' % cls, cls, '__vt', None)
        except Exception:
            return None
    # split at the first '__' that is followed by a class/function signature
    m = None
    i = 1 if s.startswith('_') and not s.startswith('__') else 0
    while True:
        j = s.find('__', i if i else 1)
        if j <= 0:
            break
        rest = s[j + 2:]
        if rest[:1] in ('F', 'Q', 'C', 't') or rest[:1].isdigit():
            m = (s[:j], rest)
            break
        i = j + 1
    if s.startswith('__') and not m:
        # operators / ctors: __ct__3FooFv, __as__3FooFRC3Foo, __dt__...
        mm = re.match(r'__([a-z]{2,3})__(.*)$', s)
        if mm:
            m = ('__%s' % mm.group(1), mm.group(2))
    if not m:
        return None
    base, rest = m
    if base.startswith('__') and base[2:] in ('ct', 'dt') or base[2:] in _OPS:
        op = base[2:]
    else:
        op = None
    try:
        d = _Dm(rest)
        cls = None
        const = False
        if d.peek() == 'C' and (d.s[d.p + 1:d.p + 2].isdigit() or d.s[d.p + 1:d.p + 2] in 'Qt'):
            const = True; d.p += 1
        if d.peek() != 'F':
            cls = d.qual()
            if d.peek() == 'C' and d.s[d.p + 1:d.p + 2] == 'F':
                const = True; d.p += 1
        if d.p == len(d.s):
            # static data member: name__Class
            return ('%s::%s' % (cls, base), cls, base, None)
        if d.peek() != 'F':
            return None
        d.p += 1
        if cls:
            d.types.append(cls)  # T0 refers to the class in member functions? (GCC: T1-based)
        params = [_fixfp(p) for p in d.params()]
        if d.p != len(d.s):
            return None
    except Exception:
        return None
    if op == 'ct':
        meth = cls.split('::')[-1].split('<')[0] if cls else base
    elif op == 'dt':
        meth = '~' + (cls.split('::')[-1].split('<')[0] if cls else base)
    elif op in _OPS:
        meth = _OPS[op]
    else:
        meth = base
    plist = [] if params == ['void'] else params
    full = '%s%s(%s)%s' % (cls + '::' if cls else '', meth, ','.join(plist), ' const' if const else '')
    return (full, cls or '', meth, plist)


# ----------------------------------------------------------------------------------------------
# Demangled-name splitting (for the .main section, which CodeWarrior already demangles)
# ----------------------------------------------------------------------------------------------

def split_signature(name):
    """'A::B::m(int,float) const' -> ('A::B', 'm', ['int','float'], const). params None if no ()."""
    n = name.strip()
    const = False
    if n.endswith(' const'):
        n2 = n[:-6]
        if n2.endswith(')'):
            n, const = n2, True
    params = None
    if n.endswith(')'):
        depth = 0
        for k in range(len(n) - 1, -1, -1):
            ch = n[k]
            if ch == ')':
                depth += 1
            elif ch == '(':
                depth -= 1
                if depth == 0:
                    break
        inner = n[k + 1:-1]
        # 'operator ()' style names: the param list is the last group
        params = _split_top(inner) if inner else []
        n = n[:k]
    parts = _split_top(n, sep='::')
    if len(parts) > 1:
        return '::'.join(parts[:-1]), parts[-1], params, const
    return '', parts[0], params, const


def _split_top(s, sep=','):
    out, depth, cur, i = [], 0, '', 0
    while i < len(s):
        ch = s[i]
        if ch in '<([':
            depth += 1
        elif ch in '>)]':
            depth -= 1
        if depth == 0 and s.startswith(sep, i):
            out.append(cur); cur = ''; i += len(sep); continue
        cur += ch; i += 1
    out.append(cur)
    return [x.strip() for x in out]


# ----------------------------------------------------------------------------------------------
# Text map
# ----------------------------------------------------------------------------------------------

_REC = re.compile(r'^  ([0-9A-F]{8}) ([0-9A-F]{8}) (\S*)\s+(.*?)\t\((.*)\)\s*$')
_TREE = re.compile(r'^(\s*)(\d+)\] (.+?)(?: \((\w+),(\w+)\))? found in (.*?)\s*$')
_UNREF = re.compile(r'^\t(.*?)\t\((.*?)\s*\)(?:\t(.*))?$')
_LINKTIME = re.compile(r'^# Link (start|end) time: (.*)$')


def classify_file(f):
    """game | ps2-game | vu | lib | crt."""
    if ' ' in f.strip() or f.lower().endswith(('.a', '.lib')) or '.a ' in f or '.lib ' in f.lower() \
            or f.upper().startswith(('LIB', 'MSL')):
        return 'lib'
    if f.endswith('.dsm') or f.endswith('.vsm'):
        return 'vu'
    if f.endswith('.cpp'):
        stem = f[:-4]
        if re.search(r'(PS2|Ps2|_PS2|IOP|Sky|DirtySock|VU0|VU1|Vu)', stem):
            return 'ps2-game'
        return 'game'
    if f.endswith(('.c', '.s')):
        return 'crt'
    return 'other'


def parse_text_map(path):
    recs, tree, unref, meta = [], [], [], {}
    section = None
    stack = []
    with open(path, 'r', encoding='latin1') as fh:
        lines = fh.read().splitlines()
    mode = 'tree'
    for ln in lines:
        if ln.startswith('# Link map of'):
            meta['entry'] = ln.split('of', 1)[1].strip(); continue
        if ln.startswith('# Unreferenced symbols'):
            mode = 'unref'; continue
        mt = _LINKTIME.match(ln)
        if mt:
            meta['link_' + mt.group(1)] = mt.group(2); continue
        if ln.startswith('# Memory map'):
            mode = 'mem'; continue
        if ln.startswith('# ') and not ln.startswith('#>'):
            mode = 'sect'; section = ln[2:].strip(); continue
        if ln.startswith('#>'):
            continue
        if mode == 'tree':
            m = _TREE.match(ln)
            if m:
                depth = int(m.group(2))
                node = (m.group(3).strip(), m.group(4) or 'section', m.group(5) or '', m.group(6).strip())
                del stack[depth - 1:]
                parent = stack[-1] if stack else None
                tree.append((parent, node, depth))
                stack.append(node)
        elif mode == 'unref':
            m = _UNREF.match(ln)
            if m:
                unref.append((m.group(1), m.group(2).strip(), m.group(3) or ''))
        elif mode == 'sect':
            m = _REC.match(ln)
            if m:
                recs.append(dict(address=int(m.group(1), 16), size=int(m.group(2), 16),
                                 section=m.group(3), name=m.group(4).strip(), file=m.group(5).strip(),
                                 outsect=section))
    return recs, tree, unref, meta


# ----------------------------------------------------------------------------------------------
# Binary map (version 1): u32 version, u32 count, count * {u32 addr, u32 size, char text[256]}
# text = "name\t(file)" for library/asm records, bare demangled name for C++ functions.
# ----------------------------------------------------------------------------------------------

def parse_binary_map(path):
    d = open(path, 'rb').read()
    ver, n = struct.unpack_from('<II', d, 0)
    if ver != 1 or 8 + n * 264 != len(d):
        raise ValueError('%s: not a version-1 binary map (ver %d, n %d, len %d)' % (path, ver, n, len(d)))
    out = []
    for i in range(n):
        o = 8 + i * 264
        a, s = struct.unpack_from('<II', d, o)
        t = d[o + 8:o + 264].split(b'\0')[0].decode('latin1')
        name, f = t, ''
        if '\t(' in t:
            name, f = t.split('\t(', 1)
            f = f.rstrip(')').strip()
        out.append(dict(address=a, size=s, name=name.strip(), file=f, index=i))
    return out


def is_text_func(r):
    return r['section'] == '.text' and r['size'] > 0 and r['name'] not in ('.text',) \
        and not r['name'].startswith(('gcc2_compiled', '__gnu_compiled'))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--map', default='build/DNAT_200.MAP')
    ap.add_argument('--binary', nargs='*', default=None)
    ap.add_argument('--out', default='build/ps2')
    ap.add_argument('--demangle')
    a = ap.parse_args()
    if a.demangle:
        print(demangle(a.demangle)); return
    if a.binary is None:
        a.binary = [p for p in ('build/B3DEBUG.MAP', 'build/B3INTERN.MAP', 'build/B3O0PCH.MAP') if os.path.exists(p)]
    os.makedirs(a.out, exist_ok=True)

    recs, tree, unref, meta = parse_text_map(a.map)
    print('%s: %d section records, %d call-tree nodes, %d unreferenced; link %s'
          % (a.map, len(recs), len(tree), len(unref), meta.get('link_start')))

    # ---- symbols.csv
    files_order = []
    seen = set()
    for r in recs:
        if r['section'] == '.text' and r['file'] not in seen:
            seen.add(r['file']); files_order.append(r['file'])
    file_index = {f: i for i, f in enumerate(files_order)}
    with open(os.path.join(a.out, 'symbols.csv'), 'w', newline='', encoding='utf-8') as fh:
        w = csv.writer(fh)
        w.writerow(['index', 'address', 'size', 'section', 'name', 'class', 'method', 'params', 'const',
                    'file', 'file_kind', 'file_index'])
        for i, r in enumerate(recs):
            cls, meth, params, const = split_signature(r['name'])
            r.update(index=i, cls=cls, meth=meth, params=params, const=const)
            w.writerow([i, '0x%08X' % r['address'], r['size'], r['section'], r['name'], cls, meth,
                        '' if params is None else ';'.join(params), int(const), r['file'],
                        classify_file(r['file']), file_index.get(r['file'], '')])

    # ---- vtables
    vts = [r for r in recs if r['section'] == '.vtables']
    with open(os.path.join(a.out, 'vtables.csv'), 'w', newline='', encoding='utf-8') as fh:
        w = csv.writer(fh)
        w.writerow(['class', 'file', 'address', 'size', 'slots'])
        for r in vts:
            cls = r['name'][:-len('::__vt')] if r['name'].endswith('::__vt') else r['name']
            w.writerow([cls, r['file'], '0x%08X' % r['address'], r['size'], max(0, (r['size'] - 8) // 4)])

    # ---- calltree (map mangled -> demangled where possible)
    dm_ok = 0
    with open(os.path.join(a.out, 'calltree.csv'), 'w', newline='', encoding='utf-8') as fh:
        w = csv.writer(fh)
        w.writerow(['depth', 'parent', 'parent_file', 'child', 'child_demangled', 'kind', 'bind', 'child_file'])
        for parent, node, depth in tree:
            dmg = demangle(node[0])
            if dmg:
                dm_ok += 1
            w.writerow([depth, parent[0] if parent else '', parent[3] if parent else '', node[0],
                        dmg[0] if dmg else '', node[1], node[2], node[3]])
    with open(os.path.join(a.out, 'unreferenced.csv'), 'w', newline='', encoding='utf-8') as fh:
        w = csv.writer(fh)
        w.writerow(['name', 'demangled', 'file', 'note'])
        for name, f, note in unref:
            dmg = demangle(name)
            w.writerow([name, dmg[0] if dmg else '', f, note])

    # demangler self-check: call-tree funcs in game files vs .main demangled names
    main_names = collections.defaultdict(set)
    for r in recs:
        if r['section'] == '.text':
            main_names[r['file']].add(r['name'].replace(' ', ''))
    tot = hit = 0
    for parent, node, depth in tree:
        if node[1] == 'func' and node[3].endswith('.cpp'):
            tot += 1
            dmg = demangle(node[0])
            if dmg and dmg[0].replace(' ', '') in main_names[node[3]]:
                hit += 1
    print('demangler: %d/%d call-tree .cpp functions reproduce the map\'s own demangled name' % (hit, tot))

    # ---- files.csv
    byfile = collections.OrderedDict((f, []) for f in files_order)
    datasz = collections.Counter()
    for r in recs:
        if is_text_func(r) and r['file'] in byfile:
            byfile[r['file']].append(r)
        elif r['section'] in ('.data', '.rodata', '.sdata', '.bss', '.sbss', '.vtables'):
            datasz[r['file']] += r['size']
    vt_by_file = collections.defaultdict(list)
    for r in vts:
        vt_by_file[r['file']].append('%s/%d' % (r['name'][:-6], max(0, (r['size'] - 8) // 4)))
    with open(os.path.join(a.out, 'files.csv'), 'w', newline='', encoding='utf-8') as fh:
        w = csv.writer(fh)
        w.writerow(['file_index', 'file', 'kind', 'start', 'n_funcs', 'code_bytes', 'data_bytes', 'classes',
                    'vtables', 'functions'])
        for f, fs in byfile.items():
            # de-duplicate aliases at the same address
            uniq = collections.OrderedDict()
            for r in fs:
                uniq.setdefault(r['address'], r)
            fs = list(uniq.values())
            classes = list(collections.OrderedDict.fromkeys(r['cls'] for r in fs if r['cls']))
            w.writerow([file_index[f], f, classify_file(f), '0x%08X' % fs[0]['address'] if fs else '',
                        len(fs), sum(r['size'] for r in fs), datasz[f], ' '.join(classes),
                        ' '.join(vt_by_file[f]), ' | '.join('%s:%d' % (r['name'], r['size']) for r in fs)])

    # ---- binary maps
    game_text = [r for r in recs if is_text_func(r) and classify_file(r['file']) in ('game', 'ps2-game')]
    def norm(n):
        # the binary maps drop trailing " const" and some spaces; compare on a normalised key
        n = n.replace(' ', '')
        return n[:-5] if n.endswith('const') and n[-6:-5] == ')' else n
    builds = collections.OrderedDict()
    builds['DNAT_200'] = {norm(r['name']): r for r in game_text}
    for p in a.binary:
        tag = os.path.splitext(os.path.basename(p))[0]
        brecs = parse_binary_map(p)
        with open(os.path.join(a.out, 'binmap_%s.csv' % tag), 'w', newline='', encoding='utf-8') as fh:
            w = csv.writer(fh)
            w.writerow(['index', 'address', 'size', 'name', 'file'])
            for r in brecs:
                w.writerow([r['index'], '0x%08X' % r['address'], r['size'], r['name'], r['file']])
        # bare (no file) sized records are C++ functions of the game + toolkit
        builds[tag] = {norm(r['name']): r for r in brecs if not r['file'] and r['size'] > 0}
        print('%s: %d records, %d bare (C++) functions, text 0x%X-0x%X'
              % (p, len(brecs), len(builds[tag]), brecs[0]['address'], brecs[-1]['address']))
    with open(os.path.join(a.out, 'builds.csv'), 'w', newline='', encoding='utf-8') as fh:
        w = csv.writer(fh)
        tags = list(builds)
        w.writerow(['name', 'file'] + ['size_' + t for t in tags] + ['order_' + t for t in tags])
        allnames = list(builds['DNAT_200'])
        extra = set()
        for t in tags[1:]:
            extra |= set(builds[t]) - set(builds['DNAT_200'])
        names_by_rank = {t: {n: k for k, n in enumerate(sorted(builds[t], key=lambda n: builds[t][n]['address']))}
                         for t in tags}
        for n in allnames + sorted(extra):
            f = builds['DNAT_200'][n]['file'] if n in builds['DNAT_200'] else ''
            w.writerow([n, f] + [builds[t][n]['size'] if n in builds[t] else '' for t in tags]
                       + [names_by_rank[t].get(n, '') for t in tags])
    # summary of build differences
    base = set(builds['DNAT_200'])
    lines = []
    for t in list(builds)[1:]:
        s = set(builds[t])
        common = base & s
        ratio = sorted(builds[t][n]['size'] / builds['DNAT_200'][n]['size'] for n in common
                       if builds['DNAT_200'][n]['size'])
        med = ratio[len(ratio) // 2] if ratio else 0
        same = sum(1 for n in common if builds[t][n]['size'] == builds['DNAT_200'][n]['size'])
        # emission order inside a file, relative to DNAT_200 (which is reverse source order)
        byf = collections.defaultdict(list)
        for n in common:
            byf[builds['DNAT_200'][n]['file']].append((builds['DNAT_200'][n]['address'], builds[t][n]['address']))
        fw = rv = 0
        for l in byf.values():
            l.sort()
            for (a1, b1), (a2, b2) in zip(l, l[1:]):
                fw += b2 > b1; rv += b2 < b1
        line = ('%-9s vs DNAT_200: %d common (%d same size), %d only there, %d only in DNAT_200; median size '
                'ratio %.2f; in-file order same %d / reversed %d'
                % (t, len(common), same, len(s - base), len(base - s), med, fw, rv))
        print('  ' + line); lines.append(line)
    with open(os.path.join(a.out, 'builds_summary.txt'), 'w') as fh:
        fh.write('\n'.join(lines) + '\n')
    with open(os.path.join(a.out, 'meta.txt'), 'w') as fh:
        for k, v in meta.items():
            fh.write('%s: %s\n' % (k, v))


if __name__ == '__main__':
    main()
