"""Rename identifiers across files (whole-word), for turning separate globals into members (esc130).

  python tools/renameident.py --map g_hudWhite=g_hud.white --map g_hudBarColour=g_hud.barColour \
      --decl-type CVec4 --container "CHud g_hud;" FILE...

Every whole-word occurrence of an OLD name becomes NEW. A definition statement on one line that starts with
--decl-type (`CVec4 a, b;  // comment`) loses its mapped declarators; when none are left the line is replaced
by --container (once per file, and only if the file does not already define it), or dropped. Prints a summary
per file; --dry writes nothing.
"""
import argparse
import re


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="+")
    ap.add_argument("--map", action="append", required=True, help="OLD=NEW")
    ap.add_argument("--decl-type", default=None)
    ap.add_argument("--container", default=None, help="definition that replaces an emptied definition line")
    ap.add_argument("--dry", action="store_true")
    a = ap.parse_args()
    mapping = dict(m.split("=", 1) for m in a.map)
    word = re.compile(r"\b(" + "|".join(re.escape(k) for k in mapping) + r")\b")
    decl = re.compile(r"^(\s*)" + re.escape(a.decl_type) + r"\s+([A-Za-z_][\w\s,]*);(.*)$") if a.decl_type else None
    cont_re = None
    if a.container:
        m = re.match(r"\s*(\w+)\s+(\w+)\s*;", a.container)
        cont_re = re.compile(r"^\s*" + re.escape(m.group(1)) + r"\s+" + re.escape(m.group(2)) + r"\s*;", re.M)
    for path in a.files:
        with open(path, encoding="utf-8", newline="") as f:
            text = f.read()
        has_cont = bool(cont_re and cont_re.search(text))
        out, n_ren, n_decl = [], 0, 0
        for line in text.splitlines(keepends=True):
            body = line.rstrip("\r\n")
            eol = line[len(body):]
            dm = decl.match(body) if decl else None
            if dm:
                names = [n.strip() for n in dm.group(2).split(",")]
                if any(n in mapping for n in names) and all(re.fullmatch(r"\w+", n) for n in names):
                    keep = [n for n in names if n not in mapping]
                    n_decl += 1
                    if keep:
                        out.append(f"{dm.group(1)}{a.decl_type} {', '.join(keep)};{dm.group(3)}{eol}")
                    elif a.container and not has_cont:
                        out.append(f"{dm.group(1)}{a.container}{eol}")
                        has_cont = True
                    continue
            new, k = word.subn(lambda m: mapping[m.group(1)], body)
            n_ren += k
            out.append(new + eol)
        new_text = "".join(out)
        if new_text != text:
            print(f"{path}: {n_ren} renamed, {n_decl} definition lines")
            if not a.dry:
                with open(path, "w", encoding="utf-8", newline="") as f:
                    f.write(new_text)


if __name__ == "__main__":
    main()
