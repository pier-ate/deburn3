"""decomp-permuter's randomizer as a second variant source for tools/permuter.py (`--gen dp|mix`, perm2).

decomp-permuter (github.com/simonlindholm/decomp-permuter, MIT) rewrites a function's C through pycparser with 37
weighted AST mutations, among them the "meaningless nudges" that shake register allocation and that our own
mutators (tools/permuter_core/mutate.py) lack: perm_temp_for_expr, perm_xor_zero, perm_add_mask, perm_mult_zero,
perm_dummy_comma_expr, perm_condition, perm_reverse_cond, perm_ins_block, perm_inline, ... It runs in its own
environment (it ships a patched pycparser), so tools/permuter_gen.py is a standalone program started with that
environment's Python; this module is our side of the pipe:

  - find decomp-permuter: $B3_DECOMP_PERMUTER, else decompdecomp's toolchain folder
    (%LOCALAPPDATA%/decompnet/toolchains/decomp-permuter), with its venv's python; absent = None (callers fall
    back to our own mutators, silently);
  - the header for a function: the project headers its TU includes (quoted #includes, followed recursively, each
    header after its own), then the TU itself with every function body cut to `;`, C++-only `#if` branches kept,
    `#if 0` dropped, and trimmed to the declarations the function names (directly or through other declarations:
    the port of decompdecomp's seeds.HeaderIndex below), since one construct pycparser can't read anywhere in a
    300 KB header stops it on every function;
  - Generator: one permuter_gen.py process per worker, JSON jobs in, variants out;
  - splice(): a variant's function body (the variant is the function alone, as permuter_gen writes it), or None
    when the randomizer changed the signature or added a helper function beside it (perm_inline).

Every variant is still judged by our harness score, exactly like our own mutators' variants: a MATCH is only ever a
harness MATCH of the built TU.
"""
import json
import os
import queue
import re
import subprocess
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import permuter_gen  # noqa: E402  (only its text helpers: msvc_as_c; it imports nothing but the stdlib)
from permuter_core.source import find_body_end  # noqa: E402

GEN = os.path.join(os.path.dirname(os.path.abspath(__file__)), "permuter_gen.py")
BATCH = 64              # variants per job (decompdecomp: ~0.15 s to write, seconds to judge)
GEN_SECONDS = 30        # a job that takes longer is stuck
MAX_HEADERS = 64
_QUOTED_INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)
_EOF = object()


def dp_dir():
    """decomp-permuter's folder (with venv/), or None."""
    d = os.environ.get("B3_DECOMP_PERMUTER") or os.path.join(
        os.environ.get("LOCALAPPDATA", os.path.expanduser("~")), "decompnet", "toolchains", "decomp-permuter")
    return d if os.path.isdir(os.path.join(d, "src")) and os.path.exists(dp_python(d)) else None


def dp_python(d):
    return os.path.join(d, "venv", "Scripts", "python.exe") if os.name == "nt" else os.path.join(d, "venv", "bin", "python")


# ---------------------------------------------------------------- the header (ported from decompdecomp)

_CONDITIONAL = re.compile(r"\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)")
_CPLUSPLUS = re.compile(r"^\s*(?:defined\s*\(?\s*)?__cplusplus\b\s*\)?\s*$")


def c_only(header, cxx=True):
    """The header without `#if 0` blocks and the branch of `__cplusplus` conditionals the other language takes
    (cxx: our code is C++, so its branch stays); other conditionals keep both branches (seeds.c_only)."""
    out, open_ = [], []
    for line in header.splitlines():
        m = _CONDITIONAL.match(line)
        if m:
            kind, cond = m.group(1), m.group(2).strip()
            is_cxx = bool(_CPLUSPLUS.match(cond))
            if kind in ("if", "ifdef"):
                open_.append([not cxx, cxx] if is_cxx else [kind == "if" and cond == "0", False])
            elif kind == "ifndef":
                open_.append([is_cxx and cxx, is_cxx and not cxx])
            elif kind in ("else", "elif") and open_:
                open_[-1][0] = open_[-1][1]
            elif kind == "endif" and open_:
                open_.pop()
            continue
        if not any(left for left, _ in open_):
            out.append(line)
    return "\n".join(out) + "\n"


_KEYWORDS = frozenset("""auto break case char const continue default do double else enum extern float for goto if
inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile
while _Bool __attribute__ __inline__ __restrict__ __extension__ asm __asm__ class public private protected virtual
operator template typename namespace using friend mutable explicit bool true false new delete this""".split())
_TAGS = frozenset(("struct", "union", "enum", "class"))
_TOKEN = re.compile(r"(?P<comment>/\*.*?\*/|//[^\n]*)|(?P<pp>^[ \t]*#(?:\\\n|[^\n])*)"
                    r"|(?P<string>\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*')|(?P<ident>[A-Za-z_]\w*)"
                    r"|(?P<punct>[{}()\[\];,:*=])", re.S | re.M)
_DEFINE = re.compile(r"\s*#\s*define\s+([A-Za-z_]\w*)")
_LINE_TAIL = re.compile(r"[ \t]*(?:/\*(?:(?!\*/)[^\n])*\*/|//[^\n]*)[ \t]*(?=\n|$)")


def _declares(tokens):
    names = set()
    top = [(k, t) for k, t, d in tokens if d == 0]
    for i, (k, t) in enumerate(top):
        if t in _TAGS and i + 1 < len(top) and top[i + 1][0] == "ident":
            after = top[i + 2][1] if i + 2 < len(top) else ";"
            if after in ("{", ":") or (after == ";" and i == 0):
                names.add(top[i + 1][1])
    if "enum" in [t for _, t, _ in tokens[:3]]:
        item = False
        for k, t, d in tokens:
            if item and d == 1 and k == "ident":
                names.add(t)
            item = (d == 0 and t == "{") or (d == 1 and t == ",")
    body_end = max((i for i, (_, t, d) in enumerate(tokens) if t == "}" and d == 0), default=-1)
    parts = [[]]
    for k, t, d in tokens[body_end + 1:]:
        if d == 0 and t == ",":
            parts.append([])
        else:
            parts[-1].append((k, t, d))
    for part in parts:
        ptr = next((j for j in range(len(part) - 2) if part[j][1] == "(" and part[j][2] == 0
                    and part[j + 1][1] == "*"), None)
        if ptr is not None:
            name = next((t for k, t, _ in part[ptr + 2:] if k == "ident"), None)
        else:
            ids = [t for k, t, d in part if k == "ident" and d == 0 and t not in _KEYWORDS]
            name = ids[-1] if ids else None
        if name:
            names.add(name)
    opener = next((i for i, (_, t, d) in enumerate(tokens) if t == "{" and d == 0), None)
    if opener and tokens[opener - 1][1] == ")" and body_end == len(tokens) - 1:
        before = tokens[:next(i for i, (_, t, d) in enumerate(tokens) if t == "(" and d == 0)]
        names.update(t for k, t, d in before[-1:] if k == "ident" and t not in _KEYWORDS)
    return names


def declarations(header):
    """[(text, names, uses)] of the header's top-level declarations, in order (seeds.declarations)."""
    out, tokens = [], []
    st = dict(start=0, fb=False)
    depth = 0

    def finish(end):
        tail = _LINE_TAIL.match(header, end)
        end = tail.end() if tail else end
        text = header[st["start"]:end].strip()
        if text and any(k != "comment" for k, _, _ in tokens):
            names = _declares([t for t in tokens if t[0] != "comment"])
            uses = {t for k, t, _ in tokens if k == "ident"} - names - _KEYWORDS
            out.append((text, frozenset(names), frozenset(uses)))
        st["start"], st["fb"] = end, False
        tokens.clear()

    for m in _TOKEN.finditer(header):
        kind, text = m.lastgroup, m.group()
        if kind == "pp":
            if depth == 0:
                finish(m.start())
                d = _DEFINE.match(text)
                if d:
                    uses = set(re.findall(r"[A-Za-z_]\w*", text[d.end():])) - _KEYWORDS - {d.group(1)}
                    out.append((text.strip(), frozenset({d.group(1)}), frozenset(uses)))
                st["start"] = m.end()
            continue
        if kind == "string":
            continue
        if text in "{([":
            if text == "{" and depth == 0:
                st["fb"] = any(t == "(" and d == 0 for _, t, d in tokens) and "=" not in {t for _, t, d in tokens if d == 0}
            tokens.append((kind, text, depth))
            depth += 1
            continue
        if text in "})]":
            depth = max(0, depth - 1)
            tokens.append((kind, text, depth))
            if text == "}" and depth == 0 and st["fb"]:
                finish(m.end())
            continue
        tokens.append((kind, text, depth))
        if text == ";" and depth == 0:
            finish(m.end())
    finish(len(header))
    return out


def used(decls, roots):
    """The declarations of the names in `roots` and of every name those mention, in the header's order."""
    by_name = {}
    for i, (_, names, _) in enumerate(decls):
        for n in names:
            by_name.setdefault(n, []).append(i)
    taken, todo = set(), list(dict.fromkeys(roots))
    queued = set(todo)
    for name in todo:
        for i in by_name.get(name, ()):
            if i not in taken:
                taken.add(i)
                more = sorted(n for n in decls[i][2] if n not in queued)
                queued.update(more)
                todo.extend(more)
    return [decls[i][0] for i in sorted(taken)]


def without_bodies(text):
    """A C++ file with each function's body cut to `;` (its definitions become prototypes)."""
    out, i, k, n = [], 0, 0, len(text)
    while k < n:
        c = text[k]
        if c in "\"'" or text.startswith("//", k) or text.startswith("/*", k):
            if c in "\"'":
                j = k + 1
                while j < n and text[j] != c:
                    j += 2 if text[j] == "\\" else 1
                k = j + 1
            elif text.startswith("//", k):
                k = text.find("\n", k) if text.find("\n", k) >= 0 else n
            else:
                k = text.find("*/", k) + 2 if text.find("*/", k) >= 0 else n
            continue
        if c == "{":
            head = re.sub(r"//[^\n]*|/\*.*?\*/", " ", text[max(i, k - 400):k], flags=re.S).rstrip()
            # a body: after `)` (or `) const`, or a constructor's initialiser list), not a struct's or an initialiser's
            if re.search(r"\)\s*(?:const\s*)?$", head) or re.search(r"\)\s*:\s*[^;{}]*\)\s*$", head):
                e = find_body_end(text, k)
                if e < 0:
                    break
                out += [text[i:k].rstrip(), ";"]
                i = k = e + 1
                continue
            e = find_body_end(text, k)     # a struct / class / namespace: walk into it (methods defined inside)
            if e < 0:
                break
            inner = without_bodies(text[k + 1:e])
            out += [text[i:k + 1], inner, "}"]
            i = k = e + 1
            continue
        k += 1
    return "".join(out) + text[i:]


def tu_header(src_path, roots_dirs):
    """The project headers `src_path` includes (recursively, each after its own includes), then its own text
    without function bodies."""
    seen = set()

    def headers(text, folder):
        out = []
        for name in _QUOTED_INCLUDE.findall(text):
            for base in [folder] + roots_dirs:
                h = os.path.normpath(os.path.join(base, name))
                if os.path.isfile(h):
                    if h not in seen and len(seen) < MAX_HEADERS:
                        seen.add(h)
                        own = open(h, encoding="utf-8", errors="replace").read()
                        out += headers(own, os.path.dirname(h)) + [own]
                    break
        return out
    text = open(src_path, encoding="utf-8", errors="replace").read()
    return "\n".join(headers(text, os.path.dirname(src_path)) + [without_bodies(text)])


_NAME = re.compile(r"[A-Za-z_]\w*")


def trimmed_header(full, source, cls=""):
    """The part of `full` the function's C (`source`) uses; `cls` (a method's class) is a root too."""
    decls = declarations(permuter_gen.msvc_as_c(c_only(full, cxx=True)))
    roots = _NAME.findall(re.sub(r"//[^\n]*|/\*.*?\*/", " ", source, flags=re.S)) + ([cls] if cls else [])
    return "\n".join(used(decls, roots))


# ---------------------------------------------------------------- the generator process

class Generator:
    """permuter_gen.py in decomp-permuter's environment, for one worker. A reader thread gives pipe reads a
    deadline (Windows select() takes sockets only)."""

    def __init__(self, d):
        flags = getattr(subprocess, "BELOW_NORMAL_PRIORITY_CLASS", 0) | getattr(subprocess, "CREATE_NO_WINDOW", 0)
        self.proc = subprocess.Popen([dp_python(d), "-I", GEN, d], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.DEVNULL, creationflags=flags)
        self._lines = queue.Queue()
        threading.Thread(target=self._read, daemon=True).start()

    def _read(self):
        try:
            for line in self.proc.stdout:
                self._lines.put(line)
        finally:
            self._lines.put(_EOF)

    def batch(self, job):
        """(variants, error): variants None with an error when the C can't be read or the process died."""
        try:
            self.proc.stdin.write(json.dumps(job).encode() + b"\n")
            self.proc.stdin.flush()
        except OSError as e:
            return None, f"generator: {e}"
        deadline = time.monotonic() + GEN_SECONDS
        out, err = [], None
        while True:
            try:
                line = self._lines.get(timeout=max(0.0, deadline - time.monotonic()))
            except queue.Empty:
                line = None
            if line is None or line is _EOF:
                self.close()
                return None, "generator stopped or hung"
            try:
                m = json.loads(line)
            except ValueError:
                continue
            if not isinstance(m, dict):
                continue
            if "done" in m:
                return (None, err) if err else (out, None)
            if "error" in m:
                err = str(m["error"])[:400]
            elif isinstance(m.get("variant"), str):
                out.append(m["variant"])

    def close(self):
        if self.proc.poll() is None:
            self.proc.kill()
        try:
            self.proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            pass


def func_name(decl):
    """The defined name in a definition head (`void CFoo::Bar(int a) const` -> CFoo::Bar)."""
    d = re.sub(r"//[^\n]*|/\*.*?\*/", " ", decl, flags=re.S)
    d = "\n".join(line for line in d.splitlines() if not line.lstrip().startswith("#"))
    d = re.sub(permuter_gen._DECLSPEC, " ", d)
    o = d.find("(")
    if d[:o].rstrip().endswith("operator"):        # operator()(...)
        o = d.find("(", d.find(")", o) + 1)
    m = re.search(r"((?:[A-Za-z_]\w*\s*::\s*)*~?(?:operator\s*\(\s*\)|[A-Za-z_]\w*))\s*$", d[:o])
    return re.sub(r"\s+", "", m.group(1)) if m else None


def splice(variant, name):
    """The body (`{...}`) of `name`'s definition in a variant, or (None, why): 'helper' when the randomizer put
    another definition beside it (perm_inline), 'missing' when the definition isn't found."""
    short = name.split("::")[-1]
    m = None
    for cand in re.finditer(rf"(?<![\w~]){re.escape(short)}\s*\(", variant):
        pre = variant[:cand.start()]
        if pre.count("{") == pre.count("}"):        # the definition, at the top level (not a call in a body)
            m = cand
            break
    if m is None:
        return None, "missing"
    brace = variant.find("{", m.end())
    if brace < 0:
        return None, "missing"
    end = find_body_end(variant, brace)
    if end < 0:
        return None, "missing"
    others = re.sub(r"//[^\n]*|/\*.*?\*/", "", variant[:m.start()] + variant[end + 1:], flags=re.S)
    if "{" in others:
        return None, "helper"
    return variant[brace:end + 1], None
