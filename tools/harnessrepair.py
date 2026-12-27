"""Take double definitions out of a harness, for tools/filemerge.py (q5x). Library; also: python tools/harnessrepair.py input/menuinput [--write]

A harness is the driver files of one source file (harness/<tu>.*.cpp) with the headers and source files they include. After a merge two of them can
bring in the same thing. `dedupe` lets every .cpp file (another source of src/, a stand-in file) enter the link once; `repair` reads the compiler's
and linker's messages and takes one definition out for each name that is defined twice:
  - text of a driver file: the item goes (an object is declared instead);
  - text of a stand-in header behind a switch: the driver's `#define SWITCH` goes; a header without a switch: its include line goes;
  - PIN_FUNC(x): the line goes.
Which side loses is the caller's choice (`loses(path)`); a name the source itself defines goes from every driver file.
"""
import glob
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
from filesplit import ANN, Refused, kind, pieces, prototype, rd  # noqa: E402
from funcsort import strip  # noqa: E402

INC = re.compile(r'^[ \t]*#[ \t]*include[ \t]+"([^"\n]+)"[^\n]*\n?', re.M)
COND = re.compile(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b\s*(.*)")


def norm(p):
    return os.path.normcase(os.path.normpath(p))


def lf(p):
    return rd(p).replace("\r\n", "\n")


def files_of(tu):
    return sorted(os.path.normpath(p) for p in glob.glob(os.path.normpath(os.path.join(ROOT, "harness", tu)) + ".*.cpp"))


def resolve(p, inc):
    for d in (os.path.dirname(p), os.path.join(ROOT, "harness"), os.path.join(ROOT, "include")):
        q = os.path.normpath(os.path.join(d, inc))
        if os.path.exists(q):
            return q
    return None


def sources(p, text=None, seen=None):
    """every .cpp file p brings in (itself included)"""
    seen = {} if seen is None else seen
    seen[norm(p)] = p
    for m in INC.finditer(lf(p) if text is None else text):
        q = resolve(p, m.group(1))
        if q and norm(q) not in seen and q.endswith((".cpp", ".inc", ".h")):
            if q.endswith(".cpp"):
                sources(q, None, seen)
    return seen


def inlined(q, host):
    """the text of harness file q for a place in file `host`: relative includes follow"""
    def one(m):
        r = resolve(q, m.group(1))
        if r and os.path.exists(os.path.join(os.path.dirname(q), m.group(1))):
            return m.group(0).replace(m.group(1), os.path.relpath(r, os.path.dirname(host)).replace("\\", "/"))
        return m.group(0)
    return INC.sub(one, lf(q))


def dedupe(tu, loses):
    """{path: new text}: each .cpp once in the link of tu"""
    out, seen = {}, set(sources(os.path.join(ROOT, "src", tu + ".cpp")))
    for p in sorted(files_of(tu), key=lambda p: (loses(p), p)):
        t = lf(p)
        for _ in range(40):
            for m in INC.finditer(t):
                q = resolve(p, m.group(1))
                if not q or not q.endswith(".cpp"):
                    continue
                c = sources(q)
                if norm(q) in seen:
                    t = t[:m.start()] + t[m.end():]
                    break
                if set(c) & seen and (os.sep + "harness" + os.sep) in q:
                    t = t[:m.start()] + inlined(q, p) + t[m.end():]
                    break
                seen |= set(c)
            else:
                break
        if t != lf(p):
            out[p] = t if strip(re.sub(r"^\s*#\s*define[^\n]*", "", t, flags=re.M)).strip() else None
    return out


def scan(text):
    """(start, end, item, switches) for every top-level item, items inside conditional blocks too"""
    out, stack, seg, at = [], [], "", 0
    pos = 0

    def flush():
        o = at
        for x in pieces(seg) if seg.strip() else []:
            out.append((o, o + len(x), x, tuple(stack)))
            o += len(x)
    cont = False
    for line in text.splitlines(True):
        m = None if cont else COND.match(line)
        cont = line.rstrip().endswith("\\")
        if m:
            try:
                flush()
            except AssertionError:
                pass
            k, c = m.group(1), re.findall(r"[A-Za-z_]\w*", m.group(2).split("//")[0])
            if k in ("ifdef", "if"):                        # a switch that must be there: X, one that must not: !X
                stack.append([("!" if re.search(r"!\s*defined\s*\(?\s*%s\b" % x, m.group(2)) else "") + x for x in c if x != "defined"])
            elif k == "ifndef":
                stack.append(["!" + x for x in c])
            elif k in ("else", "elif") and stack:
                stack[-1] = [x[1:] if x[0] == "!" else "!" + x for x in stack[-1]]
            elif k == "endif" and stack:
                stack.pop()
            seg, at = "", pos + len(line)
        else:
            seg += line
        pos += len(line)
    flush()
    return out


def defined(item):
    """linker names an item defines, without argument counts"""
    from filemerge import defines
    s = {d.split("/")[0] for d in defines(item)}
    m = re.match(r"const\b[^=;(]*\b(\w+)\s*(?:\[[^=;]*\]\s*)+=", " ".join(strip(item).split()))
    if m:
        s.add(m.group(1))
    s |= {"harness_pin_" + x for x in re.findall(r"^\s*PIN_FUNC\(\s*(\w+)\s*\)", item, re.M)}
    if re.match(r"(void\s*\*|[\w:]+)\s*(?:volatile\s+)?\w+\s*\[\]", " ".join(strip(item).split())):
        s |= set(re.findall(r"(\w+)\s*\[\]", strip(item)))
    m = re.search(r"\(\s*\w+::\*\s*(?:volatile\s+|const\s+)*(\w+)\s*\)", strip(item))
    if m and kind(item) == "object":
        s.add(m.group(1))
    return s


def names(text):
    ns = re.findall(r"error C2(?:086|370|371|374|011|369): '([^'\n]+)'", text) + re.findall(r"error C2084: function '([^'\n]+)'", text) \
        + re.findall(r'error LNK2005: "?([^"\n]+?)"? ?(?:\(\?|already)', text)
    out = []
    for full in dict.fromkeys(ns):
        m = re.search(r"((?:\w+::)*~?\w+)\s*\(", full) if "(" in full and not re.search(r"\((?:__|\w+::\*)", full) else \
            re.search(r"::\* (?:volatile |const )*(\w+)\)", full) or re.search(r"(\w+)\s*(?:\[[^\]]*\])*\s*$", full)
        if m:
            n = m.group(1)
            out.append(n.lstrip("_") if full.startswith("_") and not full.startswith("__") else n[1:] if full.startswith("__") else n)
    return list(dict.fromkeys(out))


def headers(p, text, seen=None):
    """harness headers p brings in, each with the include line of p that leads to it"""
    seen = {} if seen is None else seen
    for m in INC.finditer(text):
        q = resolve(p, m.group(1))
        if q and norm(q) not in seen and (os.sep + "harness" + os.sep) in q:
            seen[norm(q)] = (q, m.group(0))
            for k, (r, _) in headers(q, lf(q), {}).items():
                seen.setdefault(k, (r, m.group(0)))
    return seen


def take_out(p, text, name):
    """text without p's definition of name, or None"""
    for a, b, x, _ in reversed(scan(text)):
        if name in defined(x):
            if x.strip().startswith("PIN_FUNC") or "PIN_FUNC(" in x and "harness_pin_" in name:
                new = re.sub(r"[ \t]*PIN_FUNC\(\s*%s\s*\)\s*;?" % re.escape(name[12:]), "", x)
            else:
                keep = "".join(y + "\n" for y in x.split("\n") if y.startswith("// ----"))
                try:
                    new = keep + (prototype(x) if kind(x) == "object" else "")
                except Refused:
                    continue
            return text[:a] + new + text[b:]
    for q, line in headers(p, text).values():
        for _, _, x, sw in scan(lf(q)):
            if name not in defined(x):
                continue
            if q.endswith(".cpp"):                      # another driver file's text: bring it in, then look again
                t = text.replace(line, inlined(resolve(p, INC.match(line).group(1)), p), 1)
                return take_out(p, t, name) if t != text else None
            if any("!HARNESS_SECOND" in g for g in sw) and not re.search(r"^#define HARNESS_SECOND\b", text, re.M):
                m = INC.search(text)
                return text[:m.start()] + "#define HARNESS_SECOND                  // (q5x) the stand-in headers only declare what the other driver file defines\n" + text[m.start():]
            if any("!HARNESS_SECOND" in g for g in sw):
                continue
            sw = [[s for s in g if not s.startswith("!")] for g in sw]
            for s in [s for g in reversed(sw) for s in g]:
                t = re.sub(r"^[ \t]*#[ \t]*define[ \t]+%s\b[^\n]*\n" % re.escape(s), "", text, flags=re.M)
                if t != text:
                    return t
            if not any(sw):
                return text.replace(line, "", 1)
    return None


def repair(tu, text, loses):
    """{path: new text} for the double definitions in the messages; empty when nothing can be done"""
    cur = {p: lf(p) for p in files_of(tu)}
    out = {}
    own = set()
    for _, _, x, _ in scan(lf(os.path.join(ROOT, "src", tu + ".cpp"))):
        own |= defined(x)
    for n in names(text):
        hold = [(p, t) for p, t in ((p, take_out(p, cur[p], n)) for p in sorted(cur, key=lambda p: (not loses(p), p))) if t is not None and t != cur[p]]
        if not hold or len(hold) == 1 and n not in own and out:         # an earlier change of this round took the other one out
            continue
        p, t = hold[0]
        cur[p] = out[p] = t
    return out


def unresolved(tu, text):
    """{path: new text}: the driver gets /FORCE:UNRESOLVED (such a call is an opaque cdecl call) when only unresolved names are left"""
    if not re.search(r"error LNK2(?:001|019)", text) or re.search(r"error (?:C\d|LNK2005)", text):
        return {}
    fs = files_of(tu)
    if not fs or any("/FORCE:UNRESOLVED" in lf(p) for p in fs):
        return {}
    p = next((p for p in fs if p.endswith(".drv.cpp")), fs[0])
    return {p: "// HARNESS-LINK: /FORCE:UNRESOLVED\n" + lf(p)}


def errors(text, n=3):
    e = re.findall(r"^DIFF.*|error (?:C|LNK)\d+:? ?.*|.*not found.*", text, re.M)
    return [x[:130] for x in dict.fromkeys(e) if "LNK1169" not in x and "LNK1120" not in x][:n]


def harness(tu):
    import progress
    fs = progress.tu_files(os.path.normpath(os.path.join(ROOT, "src", tu + ".cpp")))[1]
    r = subprocess.run([sys.executable, os.path.join(HERE, "harness.py"), *fs, "--flags", progress.FLAGS], cwd=ROOT, capture_output=True, text=True, timeout=600)
    return r.stdout + r.stderr


if __name__ == "__main__":
    tu, write = sys.argv[1], "--write" in sys.argv
    todo = dedupe(tu, lambda p: False)
    msg = harness(tu)
    todo.update(repair(tu, msg, lambda p: False) if not todo else {})
    todo.update(unresolved(tu, msg) if not todo else {})
    for p_, t_ in todo.items():
        print(("write " if write else "would change ") + os.path.relpath(p_, ROOT))
        if write and t_ is not None:
            with open(p_, "w", encoding="utf-8", newline="") as f_:
                f_.write(t_)
    print("\n".join(errors(msg)))
