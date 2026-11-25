"""One-off bulk rename of the PC port from "b3port" to "deburn3" (2026-11-25, user request).

usage: python tools/portrename.py [--apply]

Rewrites, in port/ (C/C++/headers/markdown) and the port tools (tools/port*.py):
  b3port.exe -> deburn3.exe, b3port.map -> deburn3.map, b3port.ini -> deburn3.ini,
  the log prefix "b3port: " -> "deburn3: ", the Vulkan application name "b3port" -> "deburn3".
Left alone: B3_* environment variables, numbered agent exes (b3port17.exe ...), FFmpeg's build config
(port/audio/ffmpeg/config.h: its CC_IDENT / OS_NAME are baked into the prebuilt DLLs), docs history.
Without --apply it only lists the changes per file."""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RULES = [
    (re.compile(r"\bb3port\.(exe|map|ini)\b"), r"deburn3.\1"),
    (re.compile(r"\bb3port: "), "deburn3: "),
    (re.compile(r'pApplicationName = "b3port"'), 'pApplicationName = "deburn3"'),
]
SKIP = {os.path.normpath("port/audio/ffmpeg/config.h"), os.path.normpath("port/audio/ffmpeg/video/config.h")}


def files():
    for d, _, names in os.walk(os.path.join(ROOT, "port")):
        for n in names:
            if n.endswith((".cpp", ".h", ".c", ".md")):
                yield os.path.join(d, n)
    for n in os.listdir(os.path.join(ROOT, "tools")):
        if n.startswith("port") and n.endswith(".py") and n != "portrename.py":
            yield os.path.join(ROOT, "tools", n)


def main():
    apply = "--apply" in sys.argv
    total = 0
    for path in files():
        rel = os.path.normpath(os.path.relpath(path, ROOT))
        if rel in SKIP:
            continue
        with open(path, encoding="utf-8", newline="") as f:
            text = f.read()
        new, n = text, 0
        for rx, rep in RULES:
            new, k = rx.subn(rep, new)
            n += k
        if n:
            total += n
            print(f"{n:4d}  {rel}")
            if apply:
                with open(path, "w", encoding="utf-8", newline="") as f:
                    f.write(new)
    print(f"{total} replacements{'' if apply else ' (dry run; --apply writes)'}")


if __name__ == "__main__":
    main()
