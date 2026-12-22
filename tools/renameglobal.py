"""Rename a global in src/, include/ and harness/ and give its declarations another type.

    python tools/renameglobal.py OLD NEW "TYPE" [--apply]

For two names of one game address whose declared types differ (tools/aliasfix.py refuses those): two extern
names become two objects in the whole-program link. Declarations and definitions of the form
`[extern] <type> OLD;` become `[extern] TYPE NEW;`; every other occurrence only changes its name. Any
declaration it does not recognise is listed and nothing is written. Dry run without --apply.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main():
    args = [a for a in sys.argv[1:] if a != '--apply']
    if len(args) != 3:
        sys.exit(__doc__)
    old, new, typ = args
    word = re.compile(r'\b%s\b' % re.escape(old))
    decl = re.compile(r'^(extern\s+)?((?:unsigned\s+|signed\s+)?\w+)\s+%s(\s*;)' % re.escape(old), re.M)
    odd = re.compile(r'^\s*(?:extern\s+)?\w+[\s\w*,]*[\s*,]%s\s*[,=\[]' % re.escape(old), re.M)
    glue = '' if typ.endswith('*') else ' '
    writes, bad = [], []
    for top in ('src', 'include', 'harness'):
        for path in sorted((ROOT / top).rglob('*')):
            if path.suffix not in ('.cpp', '.h', '.inc'):
                continue
            raw = path.read_bytes()
            if old.encode() not in raw:
                continue
            text = raw.decode('utf-8')
            if odd.search(text):
                bad.append(path)
            text, ndecl = decl.subn(lambda m: (m.group(1) or '') + typ + glue + new + m.group(3), text)
            text, nuse = word.subn(new, text)
            print('%-55s %d declaration(s), %d use(s)' % (path.relative_to(ROOT).as_posix(), ndecl, nuse))
            writes.append((path, text.encode('utf-8')))
    if bad:
        sys.exit('unrecognised declarations, nothing written: ' + ', '.join(map(str, bad)))
    if '--apply' in sys.argv:
        for path, data in writes:
            path.write_bytes(data)
        print('written: %d files' % len(writes))
    else:
        print('dry run: %d files' % len(writes))


if __name__ == '__main__':
    main()
