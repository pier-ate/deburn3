"""(wb4) A native no-asm debug build with probe substitutions: the counterpart of tools/webbuild.py's
$B3_WEB_DEBUG_SUBST, so one probe (an fprintf of intermediate values) can be read on both sides.

usage: B3_PORT_EXE=deburn3_<name>.exe python tools/natdbg.py [subst.json] [--jobs 14] [portbuild filters]
  subst.json: {"src/x.cpp": [[orig, replacement], ..]} (exact text, one occurrence, no more lines than the original;
  the same file as the web side's). Builds the no-asm configuration (tools/portbuild.py --noasm --link: objects in
  build/port/obj_noasm, exe build/port/$B3_PORT_EXE; a default `portbuild.py --data` build must exist), with the
  substitutions applied to the build copies only (src/ untouched). $B3_PORT_EXE is required (never deburn3.exe).
  Probes print with __builtin_printf / printf; read them in the run's err.log.
Then compare: tools/webstate.py (per-frame state and dump diffs between a web and a native run).
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import portbuild  # noqa: E402
import portnoasm  # noqa: E402


def main():
    args = sys.argv[1:]
    exe = os.environ.get("B3_PORT_EXE", "")
    if not exe or exe.lower() in ("deburn3.exe", "deburn3_noasm.exe"):
        sys.exit("natdbg: set B3_PORT_EXE to a debug name (deburn3_<name>.exe)")
    subst = {}
    if args and args[0].endswith(".json"):
        subst = {k: [tuple(x) for x in v] for k, v in json.load(open(args.pop(0), encoding="utf-8")).items()}
    noasm = portnoasm.noasm_text

    def text(t, rel):
        t = noasm(t, rel)
        for orig, rep in subst.get(rel, ()):
            if t.count(orig) != 1:
                raise RuntimeError(f"natdbg: {rel}: substitution found {t.count(orig)} times: {orig[:80]!r}")
            t = t.replace(orig, portnoasm._pad(orig, rep))
        return t
    portnoasm.noasm_text = text
    sys.argv = [sys.argv[0], "--noasm", "--link"] + args
    return portbuild.main()


if __name__ == "__main__":
    sys.exit(main())
