"""Turn standalone globals that are really fields of a global object into member accesses (esc71).

esc70's rule (docs/research/final-link.md "esc70"): a standalone `extern` global that is really a field of
an address-taken object is not aliasable under LTCG in the final link (its loads move past pointer stores
and stay cached across calls), while the game reloads the object's field in order. This rewrites:

  1. every whole-word use of `Old` outside `//` comments becomes the member expression (`g_obj.m_field`);
  2. a line that only declares or defines `Old` (`extern int Old;`, `int Old;  // 0x...`) is removed; in a
     harness file that defines `Old` but not the object, the line becomes the object's definition
     (spec "objdef"), so the harness link still has the object.

Dry run by default (prints per-file counts); --apply writes. Spec is a JSON file:
  {"fields": {"g_feTextureId": "g_feTexDict.m_textureId"},
   "objdef": {"g_feTexDict": "CFeTexDict g_feTexDict;"},
   "skip": ["path substrings"]}

  python tools/fieldify.py build/agent_esc71/texid.json [--apply] [paths...]
"""
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


DECL_RX = re.compile(r"^\s*(extern\s+)?(?:(?:const|volatile|unsigned|signed|struct|class|enum)\s+)*[A-Za-z_][\w:<>]*\s*"
                     r"(?P<decls>[^;=(){}]*?(?:=[^;]*)?);\s*(//.*)?$")
DECLARATOR_RX = re.compile(r"^\s*\**\s*(?:volatile\s+)?([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*(=[^,]*)?\s*$")


def decl_names(line):
    # the names a whole-line declaration/definition declares, or None (`int a, *b;`, `extern short c;  // ...`)
    m = DECL_RX.match(line)
    if not m:
        return None
    names = []
    for one in m.group("decls").split(","):
        d = DECLARATOR_RX.match(one)
        if not d:
            return None
        names.append(d.group(1))
    return names


def split_comment(line):
    # code part and `//` comment part (ignores `//` inside string literals)
    in_str = None
    i = 0
    while i < len(line):
        c = line[i]
        if in_str:
            if c == "\\":
                i += 2
                continue
            if c == in_str:
                in_str = None
        elif c in "\"'":
            in_str = c
        elif line.startswith("//", i):
            return line[:i], line[i:]
        i += 1
    return line, ""


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    apply = "--apply" in sys.argv
    spec = json.load(open(args[0], encoding="utf-8"))
    fields = spec["fields"]
    objdef = spec.get("objdef", {})
    skip = spec.get("skip", [])
    paths = args[1:]
    files = []
    if paths:
        for p in paths:
            files += [p] if os.path.isfile(p) else glob.glob(os.path.join(p, "**", "*.*"), recursive=True)
    else:
        for d in ("src", "include", "harness"):
            files += glob.glob(os.path.join(ROOT, d, "**", "*.cpp"), recursive=True)
            files += glob.glob(os.path.join(ROOT, d, "**", "*.h"), recursive=True)
    use_rx = re.compile(r"(?<![\w.>])(" + "|".join(map(re.escape, fields)) + r")\b")
    objmark = spec.get("objmarker", {})
    if "--drop-objdef" in sys.argv:
        # remove the object definitions an earlier run added (`...  // esc71: was <names>`): use when the
        # harness case already defines the object in another file or an included stand-in header
        for path in sorted(set(files)):
            text = open(path, encoding="utf-8", errors="surrogateescape", newline="").read()
            if "  // esc71: was " not in text:
                continue
            keep = [l for l in text.splitlines(keepends=True) if "  // esc71: was " not in l]
            print(f"{os.path.relpath(path, ROOT)}: dropped {len(text.splitlines()) - len(keep)} object definition(s)")
            if apply:
                open(path, "w", encoding="utf-8", errors="surrogateescape", newline="").write("".join(keep))
        return
    total_uses = total_decls = 0
    for path in sorted(set(files)):
        rel = os.path.relpath(path, ROOT).replace("\\", "/")
        if any(s in rel for s in skip) or not path.endswith((".cpp", ".h")):
            continue
        text = open(path, encoding="utf-8", errors="surrogateescape", newline="").read()
        if not use_rx.search(text):
            continue
        lines = text.splitlines(keepends=True)
        out = []
        uses = decls = 0
        added = set()
        for line in lines:
            body = line.rstrip("\r\n")
            eol = line[len(body):]
            names = decl_names(body)
            if names and all(n in fields for n in names):
                hit = names[0]
                decls += 1
                obj = fields[hit].split(".")[0]
                is_def = not body.lstrip().startswith("extern")
                defined = re.search(r"^\s*\w+\s+" + re.escape(obj) + r"\s*;", text, re.M) or \
                    (obj in objmark and objmark[obj] in text)
                if rel.startswith("harness/") and is_def and obj in objdef and obj not in added and not defined:
                    out.append(objdef[obj].replace("\n", eol or "\n") + "  // esc71: was " + ", ".join(names) + eol)
                    added.add(obj)
                continue
            code, comment = split_comment(body)
            new, n = use_rx.subn(lambda m: fields[m.group(1)], code)
            uses += n
            out.append(new + comment + eol)
        if uses or decls:
            total_uses += uses
            total_decls += decls
            print(f"{rel}: {uses} uses, {decls} decl lines" + (" (+objdef)" if added else ""))
            if apply:
                open(path, "w", encoding="utf-8", errors="surrogateescape", newline="").write("".join(out))
    print(f"total: {total_uses} uses, {total_decls} decl lines" + ("" if apply else "  (dry run; --apply writes)"))


if __name__ == "__main__":
    main()
