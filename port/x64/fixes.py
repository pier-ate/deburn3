"""The 64-bit build's substitutions in the copies of single files. src/ and include/ are not touched.

SOURCE: {path: [(text, replacement)]}, in the file as written (source(), before the preprocessor): what clang does differently from MSVC.
EVERYWHERE: (pattern, replacement) for every unit's preprocessed text (apply(), before port/x64/convert.py reads it).
UNITS: {unit: [(pattern, replacement)]}, the same for one unit. Each text and pattern has to be found.
"""
import os
import re

SOURCE = {
    # __m128 is a vector here, not Microsoft's union
    "src/cg1/render2d/viewfrustum.cpp": [("    return v.m128_f32[i];", "    return v[i];")],
    # pointers to a returned temporary that are used after its end (MSVC leaves the stack slot alone): a copy with a name
    "src/physics/partdamage.cpp": [
        ("#ifndef PF_ROWS\n#define PF_ROWS(dst, src) { const CVec4 *s_ = (const CVec4 *)(src); CVec4 *d_ = (CVec4 *)(dst);",
         "#ifndef PF_ROWS\n#define PF_ROWS(dst, src) { CVec4 t_[4]; memcpy(t_, (const void *)(src), 64); const CVec4 *s_ = t_; "
         "CVec4 *d_ = (CVec4 *)(dst);")],
    "src/net/networkplayer.cpp": [
        ("        const CMatrix *rt = &CMatrix::Rotation(axis, angle * t);",
         "        const CMatrix rt_ = CMatrix::Rotation(axis, angle * t); const CMatrix *rt = &rt_;")],
    "src/camera/flyaroundcamera.cpp": [
        ("    const CMatrix *qm = &qp->ToMatrix();", "    const CMatrix qm_ = qp->ToMatrix(); const CMatrix *qm = &qm_;")],
    # arguments read as one block behind the last named one: they are consecutive on a 32-bit stack only
    "src/frontend/screens/drivermenu.cpp": [
        ("    const int *args = reinterpret_cast<const int *>(&out + 1);",
         "    int args_[16]; { va_list ap_; va_start(ap_, out); for (int k_ = 0; k_ < 16; k_++) args_[k_] = "
         "va_arg(ap_, int); va_end(ap_); } const int *args = args_;")],
    # virtual calls in statements that libclang drops, as it takes the padded structures with 8-byte pointers (convert.py calls())
    "src/race/playerflow.cpp": [
        ("m_current->OnMessage(STATEMSG_UPDATE, CStateMachine::m_context, 0, 0);",
         "((CStateMachine *)this)->m_current->OnMessage(STATEMSG_UPDATE, ((CStateMachine *)this)->m_context, 0, 0);")],
    "src/score/boostbar.cpp": [
        ("static_cast<CStateMachine &>(g_playerFlows[car->m_racer->progress.playerIndex]).Notify(",
         "((CStateMachine *)&g_playerFlows[car->m_racer->progress.playerIndex])->Notify(")],
    "src/score/score.cpp": [
        ("static_cast<CStateMachine &>(g_playerFlows[player]).Notify(what, context)",
         "((CStateMachine *)&g_playerFlows[player])->Notify(what, context)")],
    # a text constant passed as `void *`
    "src/eaonline/buddyclient.cpp": [
        ('BuddyXboxGetName(pClient->pXbox, pClient->iTitleId, "", 0x64, pClient->aXboxName);',
         'BuddyXboxGetName(pClient->pXbox, pClient->iTitleId, (void *)"", 0x64, pClient->aXboxName);')],
}
# `inline` at a member function defined in a .cpp file, or at a `__declspec(noinline)` one: other files call it, and only MSVC emits it for
# them. Each has one definition, so an ordinary one is the same.
INLINE_RE = re.compile(r"^([ \t]*)inline([ \t]+)(?=(?:__declspec\([^()]*\)\s*)*[^;{}()\n]*?\b[A-Za-z_]\w*(?:<[^<>]*>)?::~?[A-Za-z_]\w*\s*\("
                       r"|__declspec\(\s*noinline\s*\))", re.M)


def source(text, rel):
    """`rel`: the path from the repo's root"""
    if rel.startswith("src/") and rel.endswith(".cpp"):
        text = INLINE_RE.sub(r"\1/*inline*/\2", text)
    for old, new in SOURCE.get(rel, ()):
        if text.count(old) != 1:
            raise RuntimeError(f"fixes.py: {rel}: found {text.count(old)} times: {old[:80]!r}")
        text = text.replace(old, new)
    return text


EVERYWHERE = [
    # CSaveUnit holds one of Windows' OVERLAPPED (20 bytes, 32 in a 64-bit program): its 32-bit form, see Port64FileIo in port_host.cc
    (re.compile(r"\bOVERLAPPED(\s+m_overlapped;)"), r"struct { unsigned long Internal, InternalHigh, Offset, OffsetHigh; void *hEvent; }\1"),
    # the pragmas carry 32-bit names: link64.py reads them from the converted text, the linker must not
    (re.compile(r'#pragma comment\(linker, "/alternatename:(?!_Avx)([^"]+)"\)'), r'#pragma b3_alternatename "\1"'),
    # a member read as bool & behind a 4-byte pointer: clang's own code generation fails on the cast to a reference
    (re.compile(r"\(bool &\)(?=[\w(*])"), "*(bool *)&"),
    # the hand-written class tables of the cars (vehicle/cartables.h): 4-byte entries, as all tables here. A function that
    # takes the car in ECX and has a second parameter for EDX gets an entry without that one
    (re.compile(r"typedef void \(SStreamedBody::\*CarSlot\)\(\);"), "typedef Vt32Entry CarSlot;"),
    (re.compile(r"reinterpret_cast<CarSlot>\(&([\w:]+)\)"), r"(CarSlot)&Vt32Thunk<&\1>::Call"),
    (re.compile(r"\(\(const void \*\)&(PlayerCar_GatherCrashContacts|PlayerCarUpdate|CarGatherContacts|PoolCarUpdate)\)"),
     r"((const void *)&Vt32Free<&\1>::Call)"),
]

UNITS = {
    "cg1/fs/savedevice.cpp": [
        (r"(\n[^\n;{}]*CSaveDevice::\w+\()", r'\nextern "C" int Port64FileIo(int what, HANDLE h, const void *buf, unsigned long n, unsigned long *done, void *ov);\1', 1),
        (r"PortReadFile\((m_current->m_file, buffer)", r"Port64FileIo(0, \1", 0), (r"\bWriteFile\((m_current->m_file, buffer)", r"Port64FileIo(1, \1", 0),
        (r"GetOverlappedResult\(m_current->m_file, (&m_current->m_overlapped), (&\w+), wait\)", r"Port64FileIo(2 + (wait != 0), m_current->m_file, 0, 0, \2, \1)", 0)],
    # Double arithmetic that the 32-bit build does on the x87, where the game sets float precision (main.cpp, _PC_24): this step is rounded
    "vehicle/playercarphysics.cpp": [(r"\(fabs\(sideways\) \+ 1\.0f\)", "(double)(float)(fabs(sideways) + 1.0f)")],
    # a virtual function that returns a class, declared as what a 32-bit call makes of it: the address for the result comes second here
    "vehicle/networkcarphysics.cpp": [
        (r"virtual const CVec4 \*GetPos\(CVec4 \*buf\);", "virtual CVec4 GetPos();"),
        (r"Vec4Sub\(\*([^;\n]*)->GetPos\(&buf\), ", r"Vec4Sub((buf = \1->GetPos()), ")],
    "eaonline/netthread.cpp": [(r"long __cdecl _InterlockedExchange\([^)]*\);", "")],
    "eaonline/protoaries.cpp": [(r'pText = "";', 'pText = (char *)"";')],
    "frontend/online/playerlist.cpp": [(r"template <int \(\*Test\)\(BuddyRosterT \*\)>", "template <auto Test>")],
    "frontend/widgets/recordlist.cpp": [(r"template <const float \*X>", "template <auto X>")],
    "frontend/widgets/helpbar.cpp": [(r"m_texts = &help->text;", "m_texts = (const unsigned short *const *)&help->text;")],
    "gamemodes/onlinemode.cpp": [(r"const_cast<float &>\(", "*(float *)&(")],
    "renderware/audio/stream/rwastream.c": [(r"(_rwaSemaphoreCreate\()HANDLE( \*semaphore)", r"\1void *\2")],
    "renderware/audio/stream/rwafilestream.c": [(r"(_rwaSemaphoreCreate\()HANDLE( \*semaphore)", r"\1void *\2")],
    "renderware/audio/stream/rwaringbuffer.c": [(r"(_rwaSemaphoreCreate\()HANDLE( \*semaphore)", r"\1void *\2")],
    # an address in an integer is no constant here: stored before main
    "renderware/audio/xbox/rwawmasource.c": [
        (r"(wmaSourcePins = \{.*?)\(RwUInt32\)wmaSourceFormats(.*?\};)",
         r"\g<1>0\2 __attribute__((constructor)) static void WmaPins(void) { ((RwUInt32 *)&wmaSourcePins)[3] = (RwUInt32)wmaSourceFormats; }")],
}


# every unit of port/
PORT = [(re.compile(r"__declspec\(allocate\("), "__attribute__((used)) __declspec(allocate("),     # clang drops an unused static, MSVC does not
(re.compile(r"(\)(?: const)?(?: noexcept)?) override\b"), r"\1"),     # the converter makes virtual functions ordinary ones
        (re.compile(r"\bdelete ((?:\w|->|\.|\[\w+\])+);"), r"delete Wide64(\1);"),
        (re.compile(r"\((char|wchar_t) \*\*\)&p, "), r"(\1 *__ptr64 *__ptr64)&p, ")]       # strtoul's end: p is a local variable
TEXT = "(const char *__ptr64)"          # for std::string, which has no operators for 4-byte pointers

UNITS.update({
    "port/online/eagaps.cpp": [
        # the game's critical section has 28 bytes, a 64-bit one of Windows 40: it holds the address of one
        (r"static void __stdcall PortRtlEnter\(void \*cs\) \{.*?\n", "static void __stdcall PortRtlEnter(void *cs) { Port64Section(cs, 1); }\n"),
        (r"static void __stdcall PortRtlLeave\(void \*cs\) \{.*?\n", "static void __stdcall PortRtlLeave(void *cs) { Port64Section(cs, 2); }\n"),
        (r"(static void __stdcall PortRtlInit\(void \*cs\)) \{.*?\n", r"\1 { Port64Section(cs, 0); }" "\n"),
        (r"(static void __stdcall PortRtlEnter)", r'void Port64Section(void *cs, int what); \1'),
        (r"static_assert\(sizeof\(EaCritSecT\).*?;", "")],
    "port/online/xonline.cpp": [(r"addrinfo hints = \{\}, \*res = 0;", "addrinfo hints = {}; addrinfo *res = 0;"),
(r"c->Eip", "c->Rip"), (r"c->Esp", "c->Rsp"),
                                (r"AddVectoredExceptionHandler\(1, WatchVeh\)", "AddVectoredExceptionHandler(1, (PVECTORED_EXCEPTION_HANDLER)(size_t)WatchVeh)")],
    "port/audio/wma.cpp": [(r"void \*data = NULL;|void \*data = 0;", "void *__ptr32 __uptr data = 0;"), (r"(RdVar\(const uint8_t \*)&", r"\1__ptr64 &")],
    "port/audio/mixer.cpp": [(r"\bc\.E(ip|sp|bp)\b", r"c.R\1"),
                             (r"&spec, SdlCallback, ", "&spec, (SDL_AudioStreamCallback)(size_t)SdlCallback, ")],
    "port/render/interp.cpp": [(r"(const CQuatPos &cp = [^;]*?\.m_target) \? ([^;]*?->m_placement) : s_cur\.camPlacement;",
                                r"\1 ? *(const CQuatPos *)&\2 : *(const CQuatPos *)&s_cur.camPlacement;"),
                               (r"s_xPrev->item\[j\]\.v : u->v;", "&s_xPrev->item[j].v[0] : &u->v[0];")],       # clang: a phi of two kinds of pointer
    "port/audio/dsbuffer.cpp": [(r"b->name == \(name \? name : ", "*(const std::string *)&b->name == (name ? " + TEXT + "name : ")],
    "port/platform/testscript.cpp": [(r"s == kButtons\[i\]\.name", "s == " + TEXT + "kButtons[i].name"), (r"v == t\.name", "v == " + TEXT + "t.name"),
                                     (r"t\[i\] == kw\)", "t[i] == " + TEXT + "kw)")],
    "port/xd3d/shadergen.cpp": [(r'std::string\("(ab|cd)"\) \+ sfx', r'std::string("\1") + ' + TEXT + "sfx")],
    # the diagnostics that run the XBE's own x86 code
    "port/platform/xbedata.cpp": [
        (r"static void\(__cdecl \*s_portDataInit\)\(\)", "static void(__cdecl *__ptr64 s_portDataInit)()"),        # the C library reads this table
        (r"const char \*src, \*err;", "const char *src; const char *err;"), (r"PortFindXbe\(\[\]\(const char \*p\)", "PortFindXbe([](const char *__ptr64 p)"),
        (r"(?s)static std::vector<std::pair<unsigned, void \*>> s_copies;", ""),
        (r"(?s)(void \*PortLeafCopy\(unsigned va\)\n)\{.*?\n\}", r"\1{ return 0; }"),
        (r"(?s)(static void CopyLeaves\([^)]*\)\n)\{.*?\n\}", r"\1{}")],
    # its report of a crash reads 32-bit registers and stacks: port/x64/port_host.cc has the 64-bit one
    "port/platform/crash.cpp": [(r"c->E(ax|bx|cx|dx|si|di|bp|sp|ip)\b", r"c->R\1"), (r"\bc\.Eip", "c.Rip"), (r'extern "C" void __cdecl __report_gsfailure\(void\);', ""),
                                (r"(?s)(static void HookGsFailure\(\)\n)\{.*?\n\}", r"\1{}"),
                                (r"static void ShowCrash\(\)\n", "static void ShowCrash();\nvoid Port64ShowCrash() { ShowCrash(); }\nstatic void ShowCrash()\n"),
                                (r"static int s_installed = InstallCrashFilter\(\);", "int (*g_crashFilter32)() = InstallCrashFilter;")],
})


def apply(text, rel):
    for rx, new in EVERYWHERE + (PORT if rel.startswith("port/") else []):
        text = rx.sub(new, text)
    for pattern, new, *count in UNITS.get(rel, ()):
        text, n = re.subn(pattern, lambda m, new=new: m.expand(new), text, count=count[0] if count else 0)
        if not n and os.environ.get("B3_BUILD_FOR") != "linux":        # (Linux leaves out some of these lines: PORT_LINUX)
            raise RuntimeError(f"fixes.py: {rel}: not found: {pattern}")
    return text
