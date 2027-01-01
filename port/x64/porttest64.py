"""Runs tools/porttest.py with the 64-bit build, from the disc image instead of the unpacked disc (a worktree has none).

usage: python port/x64/porttest64.py saves|movies|options|determinism|timing|run .. [porttest's options]     --exe picks another build
"""
import glob
import os
import sys

import compare

porttest = compare.porttest


def main():
    iso = glob.glob(os.path.join(compare.repo_paths.INPUT_ROOT, "*.iso"))
    env = porttest.port_env

    def port_env(*a, **k):
        e = env(*a, **k)
        if iso and not os.path.isdir(e.get("B3_DVD", "")):
            e.pop("B3_DVD", None)
            e["B3_ISO"] = iso[0]
        return e
    porttest.port_env = port_env
    if "--exe" not in sys.argv:
        sys.argv += ["--exe", os.path.join(compare.ROOT, "build", "port64", "deburn3_x64.exe")]
    return porttest.main()


if __name__ == "__main__":
    sys.exit(main())
