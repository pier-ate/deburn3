"""Re-run the convention-recipe validations of docs/research/ltcg-conventions.md on fresh copies.

For each case: copy the current src/ and harness/ files into build/agent_conv/validate/<case>/, run the
match (before), apply the recipe edits (plain string replacements; a replacement that no longer applies
is reported), run the match again (after), and print both summaries plus the stand-in checks.

usage: python research/phase4/conventions/validate.py [case ...]     (default: all)
"""
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
OUT = os.path.join(ROOT, "build", "agent_conv", "validate")
PROBE = os.path.join(HERE, "..", "convprobe.py")
CONV_H = os.path.join(HERE, "conv.h")

STR = "CONV_STACK"


def inc(text, after):
    """Add #include "conv.h" after the first line containing `after`."""
    i = text.index(after)
    j = text.index("\n", i) + 1
    return text[:j] + '#include "conv.h"\n' + text[j:]


CASES = {
    # 1+2: target-side stack pins (the game passes `size` on the stack and loads it into EDX).
    "string_001": dict(
        files=["src/cg1/string/string_001.cpp", "harness/cg1/string/string_001.drv.cpp"],
        edits={"string_001.cpp": [
            ("#include \"cg1/wstring.h\"", "#include \"cg1/wstring.h\"\n#include \"conv.h\""),
            ("UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)\n{\n",
             "UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)\n{\n    CONV_STACK(size);\n"),
            ("UTF16 *WStrNCat(UTF16 *dst, const UTF16 *src, int size)\n{\n",
             "UTF16 *WStrNCat(UTF16 *dst, const UTF16 *src, int size)\n{\n    CONV_STACK(size);\n"),
        ]},
        checks=[]),
    # 3: stand-in shaped for FormatNumber/IntToWStr (out=EAX, value=ECX, 2 stack args, clobbers).
    "hud_014": dict(
        files=["src/hud/hud_014.cpp", "harness/hud/hud_014.drv.cpp", "harness/hud/hud_014.standins.cpp",
               "harness/hud/hud_standins.h"],
        edits={"hud_standins.h": [("REGEX:wchar_t \\*FormatNumber\\(wchar_t \\*out[^{]*\\{.*?\n\\}\n",
                                   """#include "conv.h"
wchar_t *volatile g_fmtOut;
volatile unsigned g_fmtVal;
volatile int g_fmtMin;
volatile wchar_t g_fmtSep;
void (*volatile g_fmtClobber)();
wchar_t *FormatNumber(wchar_t *out, unsigned value, int minDigits, wchar_t separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_fmtOut = out;
    g_fmtVal = value;
    g_fmtClobber();
    g_fmtMin = minDigits;
    g_fmtSep = separator;
    return g_fmtOut;
}
""")]},
        checks=["0x1b2ef0=?FormatNumber"]),
    # 4: SetState stand-in with `this` and the id pinned to the stack; SetupFrontEnd callee-pop.
    "gamemodes_002": dict(
        files=["src/gamemodes/gamemodes_002.cpp", "harness/gamemodes/gamemodes_002.drv.cpp",
               "harness/gamemodes/gamemodes_002.statemachine.cpp"],
        edits={
            "gamemodes_002.statemachine.cpp": [
                ("#include \"cg1/statemachine.h\"", "#include \"cg1/statemachine.h\"\n#include \"conv.h\""),
                ("void CStateMachine::SetState(CgsID id, int arg)\n{\n",
                 "void CStateMachine::SetState(CgsID id, int arg)\n{\n    CONV_STACK_THIS();\n    CONV_STACK(id);\n"),
                ("void SetupFrontEnd(CFrontEndRequest *req)", "void __stdcall SetupFrontEnd(CFrontEndRequest *req)"),
            ],
            "gamemodes_002.cpp": [("void SetupFrontEnd(CFrontEndRequest *req);",
                                   "void __stdcall SetupFrontEnd(CFrontEndRequest *req);")],
        },
        checks=["0x146e0=?SetState", "0x61fc0=SetupFrontEnd"]),
    # 5: CHudWidget::Init stand-in: `this` and its four stack ints pinned (blocker of 0x511C0).
    "hud_006": dict(
        files=["src/hud/hud_006.cpp", "harness/hud/hud_006.drv.cpp", "harness/hud/hud_006.standins.cpp",
               "harness/hud/hud_standins.h"],
        edits={"hud_standins.h": [
            ("#include \"hud/hudwidget.h\"", "#include \"hud/hudwidget.h\"\n#include \"conv.h\""),
            ("bool CHudWidget::Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags)\n{\n",
             "bool CHudWidget::Init(int nPools, int player, int nSprites, int nTexts, int anchor, int flags)\n{\n"
             "    CONV_STACK_THIS();\n    CONV_STACK(nSprites);\n    CONV_STACK(nTexts);\n    CONV_STACK(anchor);\n"
             "    CONV_STACK(flags);\n"),
        ]},
        checks=["0x4e100=?Init@CHudWidget"]),
    # 6: CLoadQueue::Load `this` on the stack; Update's callees: noreturn ShowDiscError, Open this=ESI.
    "loadqueue": dict(
        files=["src/core/loadqueue.cpp", "harness/core/loadqueue.drv.cpp", "harness/core/loadqueue.standins.cpp",
               ("include/core/loadqueue.h", "core/loadqueue.h")],
        edits={
            "loadqueue.cpp": [
                ("#include \"core/loadqueue.h\"", "#include \"core/loadqueue.h\"\n#include \"conv.h\""),
                ("int CLoadQueue::Load(const char *name, bool *done, void *buffer, int size)\n{\n",
                 "int CLoadQueue::Load(const char *name, bool *done, void *buffer, int size)\n{\n    CONV_STACK_THIS();\n"),
            ],
            "core/loadqueue.h": [("void ShowDiscError(int drive, int arg);",
                                  "__declspec(noreturn) void ShowDiscError(int drive, int arg);")],
            "loadqueue.standins.cpp": [
                ("#include \"core/loadqueue.h\"", "#include \"core/loadqueue.h\"\n#include \"conv.h\""),
                ("REGEX:void ShowDiscError\\(int drive, int arg\\)\n\\{.*?\n\\}\n",
                 """static void (*volatile g_discErrorLoop)();
void ShowDiscError(int drive, int arg)
{
    CONV_STACK(drive);
    CONV_STACK(arg);
    g_discErrorShown = drive;
    for (;;) {
        g_discErrorLoop();
        g_discErrorShown = arg;
    }
}
"""),
                ("REGEX:CStream \\*CFileDevice::Open\\(const char \\*name, int flags\\)\n\\{.*?\n\\}\n",
                 """static void (*volatile g_openClobber)();
CStream *CFileDevice::Open(const char *name, int flags)
{
    CONV_STACK(name);
    CONV_STACK(flags);
    g_openClobber();
    if (name[0] == 0 || m_unk04 == 0)
        return 0;
    g_openClobber();
    CStream *r = g_streams[(g_numStreams + flags) & 3];
    *(int *)((char *)this + 8) = 3;
    return r;
}
"""),
            ],
        },
        checks=["0x1b33a0=?Open@CFileDevice"]),
    # 7: flow_013 stand-ins (targets still differ in their own bodies).
    "flow_013": dict(
        files=["src/frontend/flow/flow_013.cpp", "harness/frontend/flow/flow_013.drv.cpp",
               "harness/frontend/flow/flow_013.state.cpp", "harness/frontend/flow/flow_013.music.cpp"],
        edits={
            "flow_013.state.cpp": [
                ("REGEX:^", "#include \"conv.h\"\n"),
                ("void CStateMachine::SetState(CgsID id, int arg)\n{\n",
                 "void CStateMachine::SetState(CgsID id, int arg)\n{\n    CONV_STACK_THIS();\n    CONV_STACK(id);\n"),
            ],
            "flow_013.music.cpp": [
                ("REGEX:^", "#include \"conv.h\"\n"),
                ("void CMusicPlayer::Restart()\n{\n", "void CMusicPlayer::Restart()\n{\n    CONV_STACK_THIS();\n"),
                ("void CMusicPlayer::Func_1552E0()\n{\n", "void CMusicPlayer::Func_1552E0()\n{\n    CONV_STACK_THIS();\n"),
            ],
            "flow_013.drv.cpp": [
                ("REGEX:^", "#include \"conv.h\"\nstatic void (*volatile g_clob1)();\nstatic void (*volatile g_clob2)();\n"),
                ("void C_vt_003AC06C::Show(int textId, int style, bool arg, float value)\n{\n",
                 "void C_vt_003AC06C::Show(int textId, int style, bool arg, float value)\n{\n"
                 "    CONV_STACK(style);\n    CONV_STACK(arg);\n    CONV_STACK(value);\n"),
                ("REGEX:(void C_vt_003AC06C::Show\\(.*?)\n\\}\n",
                 "\\1\n    for (int i = 0, j = g_screenFadeState; i < j; i++) { g_clob2(); g_screenFadeState = i + j; }\n}\n"),
                ("void CScreenFade::Reset() { a = 0; b = c; c = 0; }",
                 "void CScreenFade::Reset() { a = 0; b = c; c = 0; g_clob1(); }"),
            ],
        },
        checks=["0x146e0=?SetState", "0x155420=?Restart@", "0x1552e0=?Func_1552E0", "0x86f70=?Show@"]),
}


def apply(text, old, new):
    if old.startswith("REGEX:"):
        pat = old[6:]
        t2, n = re.subn(pat, new, text, count=1, flags=re.S | re.M)
        return t2, n > 0
    if old not in text:
        return text, False
    return text.replace(old, new, 1), True


def run_match(d, files, checks):
    cmd = [sys.executable, PROBE, "match", *[os.path.join(d, f) for f in files]]
    for c in checks:
        cmd += ["--target", c]
    r = subprocess.run(cmd + ["--out", os.path.join(d, "build")], capture_output=True, text=True)
    lines = [l for l in (r.stdout + r.stderr).splitlines() if not re.match(r"    [! ][! ] ", l)]
    return lines


def main():
    names = sys.argv[1:] or list(CASES)
    for name in names:
        case = CASES[name]
        d = os.path.join(OUT, name)
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
        shutil.copy(CONV_H, d)
        local = []
        for f in case["files"]:
            src, dst = (f, os.path.basename(f)) if isinstance(f, str) else f
            os.makedirs(os.path.dirname(os.path.join(d, dst)) or d, exist_ok=True)
            with open(os.path.join(ROOT, src), encoding="utf-8", errors="replace") as fh:
                text = fh.read().replace("\r\n", "\n")
            with open(os.path.join(d, dst), "w", encoding="utf-8") as fh:
                fh.write(text)
            if not dst.endswith(".h"):
                local.append(dst)
        print(f"=== {name}: before")
        print("\n".join(l for l in run_match(d, local, case["checks"]) if "MATCH" in l or "differs" in l
                        or "[check]" in l or "matched" in l))
        for fname, edits in case["edits"].items():
            p = os.path.join(d, fname)
            text = open(p, encoding="utf-8").read()
            for old, new in edits:
                text, ok = apply(text, old, new)
                if not ok:
                    print(f"  !! edit no longer applies in {fname}: {old[:60]!r}")
            open(p, "w", encoding="utf-8").write(text)
        print(f"--- {name}: after recipe")
        print("\n".join(run_match(d, local, case["checks"])))


if __name__ == "__main__":
    main()
