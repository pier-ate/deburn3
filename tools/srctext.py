"""Source text split into code and comments; shared by commentcheck.py, matchnotes.py and qualitymap.py."""
import collections
import re

Comment = collections.namedtuple("Comment", "start end text own_line")      # own_line: nothing but white space in front of it on its line

# comments that tools read. They are part of the build's bookkeeping and stay as they are
ANNOTATION = re.compile(r"(?://|/\*)\s*(?:FUNCTION|GLOBAL|EXTERN|TARGET|RWMATCH-FLAGS|HARNESS-ORDER|LINK-ORDER):[^\n]*?(?:0x[0-9A-Fa-f]+|$)|floatlits-ok", re.M)
# work notes: names of batches (esc123, f19a, q31x, dp1), scores ("74 -> 33", "2 -> MATCH")
BATCH = r"(?:esc\d{2,3}[a-z]?|dp\d+|rw[a-z]\w?|(?!x\d)[a-z]{1,2}\d{1,3}[a-z]{1,2}|hk\d|sv\d+)"
WORK_NOTE = re.compile(r"(?<![\w.])" + BATCH + r"(?![\w.(\[])|\b\d+\s*->\s*(?:\d+|MATCH)\b|\bMATCH\b|\bbefore the merge\b")


def comments(t):
    """every comment of C or C++ text; strings and character constants are skipped, a // comment goes on behind a backslash at its line's end"""
    out, i, n = [], 0, len(t)
    while i < n:
        c = t[i]
        if c in "\"'":
            j = i + 1
            while j < n and t[j] != c and t[j] != "\n":
                j += 2 if t[j] == "\\" else 1
            i = j + 1
        elif c == "/" and i + 1 < n and t[i + 1] in "/*":
            if t[i + 1] == "/":
                j = i
                while True:
                    k = t.find("\n", j)
                    k = n if k < 0 else k
                    if k < n and t[i:k].rstrip("\r").endswith("\\"):
                        j = k + 1
                        continue
                    break
                j = k
            else:
                k = t.find("*/", i + 2)
                j = n if k < 0 else k + 2
            ls = t.rfind("\n", 0, i) + 1
            out.append(Comment(i, j, t[i:j], not t[ls:i].strip()))
            i = j
        else:
            i += 1
    return out


def code(t):
    """the text without its comments (a comment counts as one space, as in the language)"""
    out, p = [], 0
    for c in comments(t):
        out += [t[p:c.start], " " + "\n" * (c.text.count("\n") if c.text.startswith("/*") else 0)]
        p = c.end
    return "".join(out) + t[p:]


def code_lines(t):
    """code line by line, without comments, empty lines and white space at the ends: equal lists compile to equal objects"""
    def squeeze(x):                         # not inside strings
        return "".join(q if i % 2 else re.sub(r"\s+", " ", q) for i, q in enumerate(re.split(r'("(?:\\.|[^"\\])*")', x)))
    return [x for x in (squeeze(y).strip() for y in code(t).split("\n")) if x]


def annotations(t):
    out = []
    for c in comments(t):
        for m in ANNOTATION.finditer(c.text):
            name = re.match(r"[ \t]+(?!\(|NONMATCHING\b)(\S+)", c.text[m.end():]) if "FUNCTION" in m.group(0) else None       # the symbol that harness.py reads
            out.append(re.sub(r"\s+", " ", m.group(0)) + (" " + name.group(1) if name else ""))
    return out


def blocks(t):
    """runs of // comments on lines of their own, and every other comment: [(start, end, text)]"""
    out = []
    for c in comments(t):
        if out and c.own_line and out[-1][3] and c.text.startswith("//") and out[-1][2].startswith("//") and t[out[-1][1]:c.start].count("\n") == 1:
            out[-1] = (out[-1][0], c.end, out[-1][2] + "\n" + c.text, True)
        else:
            out.append((c.start, c.end, c.text, c.own_line))
    return [b[:3] for b in out]
