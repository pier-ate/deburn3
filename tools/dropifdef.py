"""(esc676) Delete `#ifdef MACRO ... #endif` blocks of a never-defined macro from source files.

usage: python tools/dropifdef.py MACRO file [file ..] [--apply]

For the disabled old stand-ins a harness repair leaves behind (`#ifdef R2D5_OLD_STANDINS`): once the repair has
landed the blocks are dead text. Removes each block from its `#ifdef MACRO` line to the matching `#endif`
(nested #if/#ifdef/#ifndef counted); a block with an `#else` at its own level keeps the #else branch. A comment
on the `#ifdef` line (`// esc675: the real bodies now ...`) is kept as a comment line of its own. Refuses a file
where MACRO is #define'd or tested in any other way. Dry run without --apply (prints the line ranges).
"""
import re
import sys


def drop(text, macro):
    """(new text, [(first line, last line)]) with every `#ifdef macro` block removed."""
    lines = text.split('\n')
    out, spans = [], []
    i = 0
    start_re = re.compile(r'\s*#\s*ifdef\s+%s\b(.*)$' % re.escape(macro))
    while i < len(lines):
        m = start_re.match(lines[i])
        if not m:
            if re.search(r'\b%s\b' % re.escape(macro), lines[i]) and re.match(r'\s*#', lines[i]):
                raise ValueError('line %d uses %s in another directive' % (i + 1, macro))
            out.append(lines[i])
            i += 1
            continue
        note = m.group(1).strip()
        depth, j, keep, in_else = 1, i + 1, [], False
        while j < len(lines):
            s = lines[j].strip()
            if re.match(r'#\s*if', s):
                depth += 1
            elif re.match(r'#\s*endif', s):
                depth -= 1
                if depth == 0:
                    break
            elif depth == 1 and re.match(r'#\s*else', s):
                in_else = True
                j += 1
                continue
            if in_else:
                keep.append(lines[j])
            j += 1
        if j >= len(lines):
            raise ValueError('line %d: no matching #endif' % (i + 1))
        if note.startswith('//'):
            out.append(note)
        out.extend(keep)
        spans.append((i + 1, j + 1))
        i = j + 1
    return '\n'.join(out), spans


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    if len(args) < 2:
        sys.exit(__doc__)
    macro, files = args[0], args[1:]
    for p in files:
        raw = open(p, 'rb').read()
        crlf = b'\r\n' in raw
        text = raw.decode('utf-8').replace('\r\n', '\n')
        new, spans = drop(text, macro)
        print('%s: %s' % (p, ', '.join('%d-%d' % s for s in spans) or 'no block'))
        if '--apply' in sys.argv and spans:
            with open(p, 'wb') as f:
                f.write((new.replace('\n', '\r\n') if crlf else new).encode('utf-8'))


if __name__ == '__main__':
    main()
