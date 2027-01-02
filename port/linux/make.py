"""The PC port as a Linux program (x86-64): port/linux/README.md.

usage: python port/linux/make.py [--jobs 18] [--compile-only | --link-only | --no-link] [filter ..]      -> build/linux64/deburn3-linux/
       --no-link: up to objects.tar, for a link on another machine (.github/workflows/windows.yml)

Two halves. On Windows: every unit of src/ and port/ goes through the 64-bit build's converter and compiler (port/x64/build.py) into ELF
objects, which are packed with the names and tables the linker needs (link64.py's part) into build/linux64/objects.tar. On Linux (here: WSL):
port/linux/link.py compiles the system layer of this folder, builds the libraries, and links.
"""
import os
import subprocess
import sys

os.environ["B3_BUILD_FOR"] = "linux"            # convert.py and build.py read it, in the worker processes too
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(os.path.dirname(HERE), "x64"), HERE]

import build            # noqa: E402  (port/x64/build.py)
import convert          # noqa: E402


def wsl(path):
    return "/mnt/" + path[0].lower() + path[2:].replace("\\", "/")


def main():
    here = "--no-link" not in sys.argv
    if not here:
        sys.argv.remove("--no-link")
    if "--link-only" in sys.argv:
        convert.setup()
    else:
        link = "--compile-only" not in sys.argv
        if link:
            sys.argv.append("--compile-only")       # build.py's own link step is Windows'
        try:
            build.main()
        except SystemExit as e:
            if e.code or not link:
                raise
    import pack
    if not pack.pack([build.obj_path(k, r) for k, r, _ in build.units([])]):
        sys.exit(1)
    if here:
        cmd = ["wsl", "-e", "python3", wsl(os.path.join(HERE, "link.py")), wsl(convert.OUT), wsl(build.deps())]
        sys.exit(subprocess.run(cmd, timeout=3000).returncode)


if __name__ == "__main__":
    main()
