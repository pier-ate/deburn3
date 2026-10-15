"""Copy a mod between a Claude Code session's hot-reload folder and this repo.

usage: python tools/claude-mods/sync.py <dev-mods folder>/<mod> [--to-dev]

A mod being edited live sits in the session's hot-reload folder (~/.claude/dev-mods/<session>/<mod>, which only
that session watches); the repo copy under tools/claude-mods/<mod> is the one kept and shared. By default the
dev folder's source files (.claude-plugin/plugin.json, hooks/, types/; never .claude-plugin/types/, which the engine
writes) replace the repo's; --to-dev copies the other way, to resume live editing in a new session.
"""
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def files(root):
    out = []
    for d, _, names in os.walk(root):
        rel = os.path.relpath(d, root).replace("\\", "/")
        if rel.startswith(".claude-plugin/types") or "node_modules" in rel:
            continue
        for n in names:
            p = os.path.normpath(os.path.join(rel, n)).replace("\\", "/")
            if p == ".claude-plugin/plugin.json" or p.startswith(("hooks/", "types/")):
                out.append(p)
    return sorted(out)


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if not args:
        sys.exit(__doc__)
    dev = os.path.abspath(os.path.expanduser(args[0]))
    repo = os.path.join(HERE, os.path.basename(dev.rstrip("/\\")))
    src, dst = (repo, dev) if "--to-dev" in sys.argv else (dev, repo)
    for p in files(src):
        a, b = os.path.join(src, p), os.path.join(dst, p)
        if os.path.exists(b) and open(a, "rb").read() == open(b, "rb").read():
            continue
        os.makedirs(os.path.dirname(b), exist_ok=True)
        shutil.copyfile(a, b)
        print(f"copied {p}")
    gone = set(files(dst)) - set(files(src))
    for p in sorted(gone):
        print(f"only in {dst}: {p} (left as is)")


if __name__ == "__main__":
    main()
