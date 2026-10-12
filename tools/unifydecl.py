"""Unify the name and signature of free functions across src/, include/ and harness/ (esc53).

The final link (tools/finallink.py) resolves a declaration to the definition only when the decorated
names agree. Callers that store a callback's address often declared it as `void Name();` or under a
placeholder name, so the link needed an alias (aliases.csv, how=src-other-name). This rewrites them:

  1. renames: every whole-word `Old` becomes `New`;
  2. declarations `void Name(<other params>);` (one line) get the canonical parameter list, with one
     forward-declaration line for the argument types inserted before the first one in a file;
  3. definitions `void Name(<other params>) {` (harness stand-ins) get the canonical parameter list;
  4. bare address uses `= Name;` become `= (void (*)())Name;` when the declaration was `void Name();`
     (the field held a `void (*)()`); other uses already cast.

Dry run by default (prints a unified diff summary); --apply writes. Spec is a JSON file:
  {"renames": {"Old": "New"}, "protos": {"Name": "(params)"}, "fwd": "struct A; struct B;",
   "skip": ["path substrings"]}

  python tools/unifydecl.py build/agent_esc53/fecell.json [--apply] [paths...]
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def norm(s):
    return re.sub(r"\s+", " ", s.strip())


def params_equal(a, b):
    # compare types only: drop parameter names (the last identifier of each parameter)
    def types(p):
        p = p.strip()
        if p in ("", "void"):
            return []
        out = []
        for one in p.split(","):
            one = norm(one)
            one = re.sub(r"\bstruct\s+", "", one)
            m = re.match(r"^(.*?[\s\*&])(\w+)$", one)
            if m and m.group(1).strip() and not one.endswith("*"):
                one = m.group(1)
            out.append(norm(one).replace(" *", "*"))
        return out
    return types(a) == types(b)


def rewrite(text, spec):
    renames = spec.get("renames", {})
    protos = spec.get("protos", {})
    for old, new in renames.items():
        text = re.sub(r"\b%s\b" % re.escape(old), new, text)
    lines = text.split("\n")
    fwd_done = spec.get("fwd", "") == "" or norm(spec["fwd"]) in norm(text)
    out = []
    bare = set()
    for line in lines:
        new_line = line
        for name, canon in protos.items():
            m = re.match(r"^(\s*)void\s+%s\s*\(([^()]*)\)\s*;(.*)$" % re.escape(name), line)
            if m:
                if m.group(2).strip() in ("", "void"):
                    bare.add(name)
                if not params_equal(m.group(2), canon[1:-1]):
                    if not fwd_done:
                        out.append(m.group(1) + spec["fwd"] + "      // cell callback argument types (cg1/fenode.h)")
                        fwd_done = True
                    new_line = "%svoid %s%s;%s" % (m.group(1), name, canon, m.group(3))
                break
            m = re.match(r"^(\s*)void\s+%s\s*\(([^()]*)\)(\s*\{.*)$" % re.escape(name), line)
            if m:
                if not params_equal(m.group(2), canon[1:-1]):
                    if not fwd_done:
                        out.append(m.group(1) + spec["fwd"] + "      // cell callback argument types (cg1/fenode.h)")
                        fwd_done = True
                    new_line = "%svoid %s%s%s" % (m.group(1), name, canon, m.group(3))
                break
        out.append(new_line)
    text = "\n".join(out)
    for name in bare:
        text = re.sub(r"=\s*%s\s*;" % re.escape(name), "= (void (*)())%s;" % name, text)
    return text


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    apply = "--apply" in sys.argv
    spec = json.load(open(args[0]))
    roots = args[1:] or ["src", "include", "harness"]
    skip = spec.get("skip", [])
    changed = []
    for r in roots:
        r = os.path.join(ROOT, r)
        walk = [(os.path.dirname(r), [], [os.path.basename(r)])] if os.path.isfile(r) else os.walk(r)
        for dp, dn, fn in walk:
            for f in fn:
                if not f.endswith((".cpp", ".h")):
                    continue
                path = os.path.join(dp, f)
                rel = os.path.relpath(path, ROOT).replace("\\", "/")
                if any(s in rel for s in skip):
                    continue
                old = open(path, encoding="utf-8", newline="").read()
                new = rewrite(old, spec)
                if new != old:
                    changed.append(rel)
                    n = sum(1 for a, b in zip(old.split("\n"), new.split("\n")) if a != b)
                    print("%s: %d line(s)" % (rel, n))
                    if apply:
                        open(path, "w", encoding="utf-8", newline="").write(new)
    print("%d file(s) %s" % (len(changed), "written" if apply else "would change (dry run)"))


if __name__ == "__main__":
    main()
