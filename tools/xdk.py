"""Run an XDK 5849 tool with INCLUDE/LIB/PATH set up.

usage: python tools/xdk.py {cl|link|lib|imagebld} [args...]

Arguments are passed through untouched (no MSYS path mangling happens here,
but call with MSYS_NO_PATHCONV=1 from Git Bash so /FLAGS survive the shell).
"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
XDK = repo_paths.sdk("xdk5849", "XDK")
VC71 = os.path.join(XDK, "xbox", "bin", "vc71")
TOOLS = {
    "cl": os.path.join(VC71, "CL.Exe"),
    "link": os.path.join(VC71, "Link.Exe"),
    "lib": os.path.join(VC71, "Lib.Exe"),
    "imagebld": os.path.join(XDK, "xbox", "bin", "imagebld.exe"),
}


def env():
    e = dict(os.environ)
    e["INCLUDE"] = os.path.join(XDK, "xbox", "include")
    e["LIB"] = os.path.join(XDK, "xbox", "lib")
    e["PATH"] = VC71 + os.pathsep + os.path.join(XDK, "xbox", "bin") + os.pathsep + e.get("PATH", "")
    return e


def run(tool, args, **kw):
    return subprocess.run([TOOLS[tool], *args], env=env(), **kw)


if __name__ == "__main__":
    if len(sys.argv) < 2 or sys.argv[1] not in TOOLS:
        sys.exit(__doc__)
    sys.exit(run(sys.argv[1], sys.argv[2:]).returncode)
