"""Compiler-warning behaviour scan (esc634 / esc635).

Compiles every src/ TU on its own WITHOUT /GL (plain /O2 /W4 so the optimiser's flow analysis runs) and collects
selected warnings, each attributed to the enclosing `// FUNCTION: 0x<va>` annotation. The default set is the
uninitialised-local pair C4700 (used without having been initialized) / C4701 (may be used ...): esc634 found a real
behaviour bug with it (0x111CD0: a call the game makes only inside `if (scoreHeat)` was unconditional in ours, and
added uninitialised stack values to the breaker times on every car-car hit).

Most C4701 rows are the original's own unset reads, reproduced on purpose (switch without a default, if-chain
without an else, zero-trip loop): confirm in the game's bytes (tools/xbedis.py) before "fixing" anything, and note
the original's bug in the function annotation instead.

usage:
  python tools/warnscan.py [tu-substr ..] [--jobs 8] [--extra 4706,4553] [--all-warnings] [--inscope] [--out F]

  tu-substr      only TUs whose path contains one of these (default: every src/**/*.cpp)
  --extra N,..   more warning numbers to collect besides 4700,4701; `useful` = the reviewed low-noise set
                 (see "Extra warnings" below), e.g. --extra useful or --extra useful,4244
  --all-warnings collect every warning (noise survey; prints a count per number)
  --inscope      skip TUs listed in build/lowprio_tus.txt (net/online/debug); otherwise they are scanned and the
                 `lowprio` column says so
  --out F        default build/reports/warnscan.tsv

Output columns: warning, tu, file, line, va, func, lowprio, variable/message, source line. A warning inside a header
is reported once (first TU that hit it), with no va. Objects go to a temp dir under build/ that is deleted at the
end. ~3 min for ~450 TUs at --jobs 8.

Extra warnings (esc635 survey of the 454 in-scope TUs, every warning collected; counts are warnings):
  `--extra useful` = 4806 (bool compared with a constant it can never equal: 6, found the CB3SatNavComponent
  m_8e4 state byte declared bool, 0xE1CA0 `m_8e4 == 2`), 4805 (bool/char mix: 1), 4706 (assignment in a
  condition: 1), 4309 (constant truncated: 3), 4288 (VC7.1 for-scope: 88, but only rows where VC resolves the name
  to the for-loop variable are kept, i.e. where a conforming compiler would read another variable: 0 kept),
  4553/4552/4554/4715/4307/4146 (0 rows today; cheap insurance). All reviewed rows were benign except 4806.
  Noise, never worth a tree-wide pass: 4201 (1200, nameless struct), 4244 (588 conversions), 4127 (202 constant
  conditions), 4245 (98), 4099 (85 class/struct), 4725 (84 fdiv), 4100/4189 (unused), 4310, 4238, 4630, 4800 (4:
  bool conversions), 4702 (2 unreachable `return` after a switch), 4018 (3 signed/unsigned: intended).
"""
import argparse
import collections
import os
import re
import shutil
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import xdk  # noqa: E402

ROOT = repo_paths.ROOT
SRC_ROOT = os.environ.get("B3_SRC_ROOT", ROOT)
DEFAULT = {4700, 4701}
USEFUL_EXTRA = {4806, 4805, 4706, 4553, 4552, 4554, 4715, 4307, 4146, 4309, 4288}
CL_FLAGS = ["/nologo", "/c", "/O2", "/Ob1", "/G6", "/arch:SSE", "/W4", "/D_XBOX", "/DNDEBUG"]

WARN_RE = re.compile(r"^(?P<file>.+?)\((?P<line>\d+)\)\s*:\s*warning C(?P<num>\d{4}):\s*(?P<msg>.*)$")
FUNC_RE = re.compile(r"//\s*FUNCTION:\s*0x([0-9A-Fa-f]+)\s*(\S*)")
VAR_RE = re.compile(r"local variable '([^']+)'")


USED_RE = re.compile(r"^\s+.+?\((\d+)\)\s*:\s*definition of '[^']+' used")


def parse_warnings(text):
    """cl output -> [(file, line, num, msg)]. A C4288's indented `definition of 'i' used` note line is folded into
    the message as ` [used L<n>]`."""
    out = []
    for raw in text.splitlines():
        m = WARN_RE.match(raw.strip())
        if m:
            out.append((m.group("file"), int(m.group("line")), int(m.group("num")), m.group("msg").strip()))
            continue
        u = USED_RE.match(raw)
        if u and out:
            f, l, n, msg = out[-1]
            out[-1] = (f, l, n, msg + " [used L%s]" % u.group(1))
    return out


def c4288_risky(lines, msg):
    """C4288 changes behaviour under standard for-scope only when VC7.1 resolves the name to the for-loop's
    variable (the `used` definition line is a `for (`); esc635: in every in-scope row it was the later
    declaration, which is also what a conforming compiler picks."""
    m = re.search(r"\[used L(\d+)\]", msg)
    if not m:
        return True
    n = int(m.group(1))
    return 0 < n <= len(lines) and "for" in lines[n - 1]


def enclosing_function(lines, lineno):
    """(va, name) of the last `// FUNCTION:` annotation at or above 1-based lineno, or (None, '')."""
    for i in range(min(lineno, len(lines)) - 1, -1, -1):
        m = FUNC_RE.search(lines[i])
        if m:
            return int(m.group(1), 16), m.group(2)
    return None, ""


def list_tus(filters, inscope, low):
    tus = []
    for dp, _dn, fn in os.walk(os.path.join(SRC_ROOT, "src")):
        for f in fn:
            if not f.endswith(".cpp") or f.startswith("_variant_"):
                continue
            rel = os.path.relpath(os.path.join(dp, f), SRC_ROOT).replace("\\", "/")
            if filters and not any(s.lower() in rel.lower() for s in filters):
                continue
            if inscope and rel in low:
                continue
            tus.append(rel)
    return sorted(tus)


def compile_one(rel, objdir):
    obj = os.path.join(objdir, re.sub(r"[/\\.]", "_", rel) + ".obj")
    r = xdk.run("cl", CL_FLAGS + ["/I" + os.path.join(SRC_ROOT, "include"), "/I" + os.path.join(SRC_ROOT, "harness"),
                                  os.path.join(SRC_ROOT, rel), "/Fo" + obj], capture_output=True, text=True)
    try:
        os.remove(obj)
    except OSError:
        pass
    return rel, parse_warnings(r.stdout + r.stderr), r.returncode


_file_cache = {}


def file_lines(path):
    key = os.path.normcase(os.path.abspath(path))
    if key not in _file_cache:
        try:
            with open(path, encoding="utf-8", errors="replace") as f:
                _file_cache[key] = f.read().splitlines()
        except OSError:
            _file_cache[key] = []
    return _file_cache[key]


def relpath(path):
    try:
        return os.path.relpath(path, SRC_ROOT).replace("\\", "/")
    except ValueError:
        return path.replace("\\", "/")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("filters", nargs="*")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--extra", default="", help="comma list of warning numbers, or 'useful'")
    ap.add_argument("--all-warnings", action="store_true")
    ap.add_argument("--inscope", action="store_true")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "warnscan.tsv"))
    a = ap.parse_args(argv)

    want = set(DEFAULT)
    for tok in filter(None, (t.strip() for t in a.extra.split(","))):
        if tok == "useful":
            want |= USEFUL_EXTRA
        else:
            want.add(int(tok.upper().lstrip("C")))
    lowfile = os.path.join(ROOT, "build", "lowprio_tus.txt")
    low = set()
    if os.path.exists(lowfile):
        low = {l.strip().replace("\\", "/") for l in open(lowfile) if l.strip()}
    tus = list_tus(a.filters, a.inscope, low)
    if not tus:
        sys.exit("no TUs match")

    os.makedirs(os.path.join(ROOT, "build"), exist_ok=True)
    objdir = tempfile.mkdtemp(prefix="warnscan_", dir=os.path.join(ROOT, "build"))
    try:
        with ThreadPoolExecutor(a.jobs) as ex:
            results = list(ex.map(lambda t: compile_one(t, objdir), tus))
    finally:
        shutil.rmtree(objdir, ignore_errors=True)

    rows, seen, counts, failed = [], set(), collections.Counter(), []
    for rel, warns, rc in results:
        if rc != 0 and not warns:
            failed.append(rel)
        for path, line, num, msg in warns:
            counts[num] += 1
            if not a.all_warnings and num not in want:
                continue
            frel = relpath(path)
            key = (frel.lower(), line, num, msg)
            if key in seen:
                continue
            seen.add(key)
            lines = file_lines(path)
            if num == 4288 and not a.all_warnings and not c4288_risky(lines, msg):
                continue
            va, name = (None, "")
            if frel.lower() == rel.lower():
                va, name = enclosing_function(lines, line)
            m = VAR_RE.search(msg)
            text = lines[line - 1].strip() if 0 < line <= len(lines) else ""
            rows.append((num, rel, frel, line, va, name, rel in low, m.group(1) if m else msg, text))
    rows.sort(key=lambda r: (r[0], r[1], r[3]))

    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("warning\ttu\tfile\tline\tva\tfunc\tlowprio\tvar_or_msg\tsource\n")
        for num, rel, frel, line, va, name, lp, var, text in rows:
            f.write("C%04d\t%s\t%s\t%d\t%s\t%s\t%s\t%s\t%s\n" % (
                num, rel, frel, line, "0x%X" % va if va is not None else "", name, "low" if lp else "",
                var.replace("\t", " "), text.replace("\t", " ")[:160]))
    print("%d TUs, %d rows -> %s" % (len(tus), len(rows), a.out))
    if a.all_warnings or a.extra:
        for num, n in counts.most_common():
            print("  C%04d %6d%s" % (num, n, "  (collected)" if a.all_warnings or num in want else ""))
    for rel in failed:
        print("compile failed (no warnings parsed): %s" % rel)
    print("done")
    return 0


if __name__ == "__main__":
    sys.exit(main())
