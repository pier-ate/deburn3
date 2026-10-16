"""Reorder the arguments of every call to one function, in place (esc99).

usage: python tools/swapcallargs.py --name Draw2DRects --order 1,2,0,3,4 [--dry] FILE...

Every `Name(a0, a1, ..., an)` call with exactly len(order) top-level arguments becomes
`Name(a[order[0]], a[order[1]], ...)`. Declarations and definitions (a type word before the name
on the same line, or a parameter list containing type keywords) and comment lines are left alone.
Prints the number of rewritten calls per file. Use it when a callee's declaration order is
corrected (R9: the declaration order shows in every caller's register set-up order), e.g.
Draw2DRects 0x1C7430 / Draw2DTexturedStrip 0x1C7710: (corners, colour, origin, count, uvs) ->
(colour, origin, corners, count, uvs) = --order 1,2,0,3,4.
"""
import re
import sys


def split_args(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch == ',' and depth == 0:
            out.append(cur)
            cur = ''
            continue
        if ch in '([{':
            depth += 1
        elif ch in ')]}':
            depth -= 1
        cur += ch
    out.append(cur)
    return out


DECL = re.compile(r'(^|\W)(void|int|unsigned|float|bool|char|static|inline|extern)\s*\*?\s*$')
PARAM_DECL = re.compile(r'^\s*(const\s+)?(CVec2|CVec4|C2DColour|int|float|unsigned|void)\s*\*?\s*\w+\s*$')


def rewrite(text, name, order):
    res, i, n = '', 0, 0
    pat = re.compile(r'\b%s\s*\(' % re.escape(name))
    while True:
        m = pat.search(text, i)
        if not m:
            return res + text[i:], n
        line_start = text.rfind('\n', 0, m.start()) + 1
        prefix = text[line_start:m.start()]
        j, depth = m.end(), 1
        while depth:
            if text[j] == '(':
                depth += 1
            elif text[j] == ')':
                depth -= 1
            j += 1
        args = split_args(text[m.end():j - 1])
        skip = (prefix.lstrip().startswith('//') or DECL.search(prefix) or len(args) != len(order)
                or any(PARAM_DECL.match(a) for a in args))
        if skip:
            res += text[i:j]
        else:
            a = [x.strip() for x in args]
            res += text[i:m.end()] + ', '.join(a[k] for k in order) + ')'
            n += 1
        i = j


def main():
    argv = sys.argv[1:]
    name = argv[argv.index('--name') + 1]
    order = [int(x) for x in argv[argv.index('--order') + 1].split(',')]
    files = [a for k, a in enumerate(argv) if not a.startswith('--') and argv[k - 1] not in ('--name', '--order')]
    for f in files:
        text = open(f, encoding='utf-8', newline='').read()
        out, n = rewrite(text, name, order)
        print(f'{f}: {n} call(s) rewritten')
        if n and '--dry' not in argv:
            open(f, 'w', encoding='utf-8', newline='').write(out)


if __name__ == '__main__':
    main()
