"""Scratch variant files (`_variant_<pid>_<n>.cpp`) that older tools wrote next to a TU in src/.

tools/variants.py used to keep each variant beside the original TU (for relative #includes, which no src file
uses) and deleted it in a `finally`; a killed or timed-out run left the file behind, and a stale variant carries
the TU's `// FUNCTION:` annotations (tools1104b: five were found in one day). variants.py now writes its copies
under build/variants/, and every tool that scans src/ skips these names. This module holds the shared tests:

  is_variant_scratch(path)  the basename starts with `_variant_` (any directory)
  variant_pid(path)         the <pid> of `_variant_<pid>_<n>.cpp`, else None
  pid_alive(pid)            whether a process with that id exists (Windows: OpenProcess; POSIX: kill 0)
  stale_variants(root)      src/**/_variant_<pid>_*.cpp whose writer process is gone
  remove_stale_variants()   deletes those (returns the removed paths)

usage: python tools/scratchfiles.py [--remove]    lists (or deletes) the stale ones
"""
import glob
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
_RE = re.compile(r"^_variant_(\d+)_")


def is_variant_scratch(path):
    return os.path.basename(str(path).replace("\\", "/")).startswith("_variant_")


def variant_pid(path):
    m = _RE.match(os.path.basename(str(path).replace("\\", "/")))
    return int(m.group(1)) if m else None


def pid_alive(pid):
    if pid is None or pid <= 0:
        return False
    if pid == os.getpid():
        return True
    if os.name == "nt":
        import ctypes
        k32 = ctypes.windll.kernel32
        h = k32.OpenProcess(0x1000, False, pid)   # PROCESS_QUERY_LIMITED_INFORMATION
        if not h:
            return k32.GetLastError() == 5        # ERROR_ACCESS_DENIED: exists, owned by someone else
        try:
            code = ctypes.c_ulong()
            if k32.GetExitCodeProcess(h, ctypes.byref(code)):
                return code.value == 259           # STILL_ACTIVE
            return True
        finally:
            k32.CloseHandle(h)
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    except PermissionError:
        return True
    return True


def stale_variants(root=ROOT):
    """src/**/_variant_<pid>_*.cpp whose pid no longer runs (files without a pid are left alone)."""
    out = []
    for f in glob.glob(os.path.join(root, "src", "**", "_variant_*.cpp"), recursive=True):
        pid = variant_pid(f)
        if pid is not None and not pid_alive(pid):
            out.append(f)
    return sorted(out)


def remove_stale_variants(root=ROOT):
    gone = []
    for f in stale_variants(root):
        try:
            os.remove(f)
            gone.append(f)
        except OSError:
            pass
    return gone


if __name__ == "__main__":
    fs = remove_stale_variants() if "--remove" in sys.argv else stale_variants()
    for f in fs:
        print(("removed " if "--remove" in sys.argv else "") + os.path.relpath(f, ROOT))
    if not fs:
        print("no stale _variant_ files in src/")
