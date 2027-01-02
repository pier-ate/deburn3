// PC port: test aids for tools/porttest.py (port/include/port/testscript.h; docs/research/port-testing.md).
//
// $B3_TESTSCRIPT=<file>: a scene script, one command per line (# comments), run at the end of every simulation Swap
// on the game's thread, so with the virtual clock and the sync aids (B3_DVDSYNC, B3_AUDIO_NULLSYNC, B3_FIXEDTIME) a
// script does the same thing at the same frames every run. Commands:
//   mark <name>                         log `deburn3: script mark <name> frame F steps S` (porttest splits scenes)
//   wait <cond..> [timeout <frames>]    until every condition holds (default timeout: `timeout` below, 3600)
//   frames <n>                          wait n frames
//   press <btn>[:hold] [pad <n>]        hold the button `hold` frames (default 6), then 6 frames released
//   press <btn>[:hold] [pad <n>] until <cond..> [every <n>] [tries <k>]
//                                       press, wait up to `every` frames (default 90) for the conditions, press again,
//                                       at most k presses (default 8): press-until-accepted
//   hold <btn> [pad <n>] <frames>       hold in the background (0 = until `release`)
//   release <btn>|all [pad <n>]
//   cursor <va>[/size] <value> <dec-btn> <inc-btn>   tap inc-btn while the value is below, dec-btn while above
//                                       (24 frames between taps, 12 taps at most), done after two equal reads
//   shot <name> [<n> [<every>]]         shot_<name>.png (n > 1: shot_<name>.<i>.png every `every` frames, default 2)
//   poke <va>[/size] <value>            write memory (size 1, 2 or 4; default 4)
//   pin <va>[/size] <value>             write memory now and again after every Swap until `unpin <va>|all`
//                                       (forced race results: port-testing.md "Unlocks and forced results")
//   hash <name> <va>:<len>[,<va>:<len>..]   log `deburn3: script hash <name> <fnv32>` of those bytes
//   peek <va>[/size]                    log `deburn3: script peek <va>/<size> = <hex> (<unsigned>, <float>)` (agent 50)
//   dump <name>                         the game's data 0x3B2360..0x759000 to dump_<name>.bin (finding cursors etc.)
//   log <text..>   timeout <frames>   stay (do not exit at the end)   exit [<code>]
// Conditions (all must hold): screen=<+off|0xptr> screen!=<..> screenchanged (since the step began), task=fe|race|
//   split|online|boot|<0xptr>, phase=<n> (g_frontEndShared.m_phase), flow=<0x..> flowchanged, pause, nopause, hud, hudhidden,
//   racestep>=<n> (1/60 s steps of the world clock since the last race start), steps>=<n> (g_frameCount),
//   frame>=<n>, after=<n> (frames since the step began), file:<substring> (a file opened since the step began),
//   mem:<va>[/size]<op><value> (op == != >= <= > <), memchanged:<va>[/size].
// Screens are named by their offset in g_screenMgr 0x559390 (`screen=+0x37F8`), as tools/xemurun.py's
// `screen=0x559390+0x37f8` anchors on the original, so one scene description fits both. Port screens by name:
// `screen=mpchoice` (the merged main menu's LOCAL / ONLINE choice; `cursor mpchoice <0|1> up down` moves its cursor).
// A failed wait / press / cursor prints `deburn3: script FAIL line <n>: <text>` and exits with code 3; the end of the
// script prints `deburn3: script done` and exits 0.
#include <port/interp.h>
#include <port/mpmenu.h>
#include <port/testscript.h>
#include <port/window.h>

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <string>
#include <vector>

namespace {

// game state at its Xbox addresses (the port keeps the game's data there: pc-port.md "Port data")
const unsigned kCurrentScreen = 0x557A70;   // g_frontEndShared.m_screen (include/frontend/screenmgr.h)
const unsigned kScreenPhase = 0x557A64;     // g_frontEndShared.m_phase
const unsigned kScreenMgr = 0x559390;       // g_screenMgr
const unsigned kMenuFlowState = 0x567174;   // g_menuFlow + 4: the menu flow's current state
const unsigned kGameCurrent = 0x4D5370;     // g_game.current (CB3Game 0x4A71A0 + 0x2E1D0): the running task
const unsigned kGameMode = 0x4D53B8;        // g_game.mode (+0x2E218)
const unsigned kFeLocalPlayer = 0x4D537C;   // g_game.feLocalPlayer (+0x2E1DC): the pausing player, -1 none
const unsigned kHudHidden = 0x73BACA;       // g_player1Crashing (byte)
const unsigned kWorldTime = 0x60EA20;       // g_worldTime (float)
const unsigned kFrameCount = 0x4A1EB4;      // g_frameCount
const struct { const char *name; unsigned addr; } kTasks[] = {
    {"fe", 0x4A71A0 + 0x2CE68}, {"race", 0x4A71A0 + 0x2D430}, {"split", 0x4A71A0 + 0x2D5F8},
    {"online", 0x4A71A0 + 0x2D7C8}, {"boot", 0x4A71A0 + 0x2D0F0},
};

enum : uint16_t { BTN_UP = 1, BTN_DOWN = 2, BTN_LEFT = 4, BTN_RIGHT = 8, BTN_START = 0x10, BTN_BACK = 0x20,
                  BTN_LTHUMB = 0x40, BTN_RTHUMB = 0x80 };
enum { AN_A, AN_B, AN_X, AN_Y, AN_BLACK, AN_WHITE, AN_LT, AN_RT };
const struct { const char *name; int digital, analog; } kButtons[] = {
    {"up", BTN_UP, -1}, {"down", BTN_DOWN, -1}, {"left", BTN_LEFT, -1}, {"right", BTN_RIGHT, -1},
    {"start", BTN_START, -1}, {"back", BTN_BACK, -1}, {"ls", BTN_LTHUMB, -1}, {"rs", BTN_RTHUMB, -1},
    {"a", 0, AN_A}, {"b", 0, AN_B}, {"x", 0, AN_X}, {"y", 0, AN_Y}, {"black", 0, AN_BLACK},
    {"white", 0, AN_WHITE}, {"lt", 0, AN_LT}, {"rt", 0, AN_RT},
    {"sleft", 0, -2}, {"sright", 0, -3}, {"sup", 0, -4}, {"sdown", 0, -5},
};

#ifdef PORT_LINUX
extern "C" int PortCopyMemory(void *to, const void *from, size_t n);    // port/linux/memory.c: 0 instead of a fault
bool ReadMem(unsigned va, int size, unsigned *out)
{
    *out = 0;
    return va >= 0x10000 && PortCopyMemory(out, (const void *)(size_t)va, size == 1 || size == 2 ? size : 4);
}
bool WriteMem(unsigned va, int size, unsigned value)
{
    return va >= 0x10000 && PortCopyMemory((void *)(size_t)va, &value, size == 1 || size == 2 ? size : 4);
}
unsigned Rd(unsigned va) { unsigned v; ReadMem(va, 4, &v); return v; }
#else
bool ReadMem(unsigned va, int size, unsigned *out)
{
    *out = 0;
    if (va < 0x10000)
        return false;
    __try {
        if (size == 1)
            *out = *(volatile unsigned char *)(size_t)va;
        else if (size == 2)
            *out = *(volatile unsigned short *)(size_t)va;
        else
            *out = *(volatile unsigned *)(size_t)va;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
unsigned Rd(unsigned va) { unsigned v; ReadMem(va, 4, &v); return v; }
bool WriteMem(unsigned va, int size, unsigned value)
{
    if (va < 0x10000)
        return false;
    __try {
        if (size == 1)
            *(volatile unsigned char *)(size_t)va = (unsigned char)value;
        else if (size == 2)
            *(volatile unsigned short *)(size_t)va = (unsigned short)value;
        else
            *(volatile unsigned *)(size_t)va = value;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
#endif

struct Hold {
    uint32_t pad;
    int button;        // index into kButtons
    uint32_t until;    // frame (exclusive); 0xFFFFFFFF = until released
};
std::vector<Hold> s_holds;

enum AtomKind { A_SCREEN, A_SCREEN_NE, A_SCREEN_CHANGED, A_TASK, A_PHASE, A_FLOW, A_FLOW_CHANGED, A_PAUSE,
                A_NOPAUSE, A_HUD, A_HUDHIDDEN, A_RACESTEP, A_STEPS, A_FRAME, A_AFTER, A_FILE, A_MEM, A_MEMCHANGED };
struct Atom {
    AtomKind kind;
    unsigned va = 0, value = 0;
    int size = 4;
    int op = 0;        // 0 == 1 != 2 >= 3 <= 4 > 5 <
    std::string text;
    unsigned base = 0; // memchanged: the value when the step began
};

enum CmdKind { C_MARK, C_WAIT, C_FRAMES, C_PRESS, C_HOLD, C_RELEASE, C_CURSOR, C_SHOT, C_POKE, C_HASH, C_LOG,
               C_TIMEOUT, C_STAY, C_EXIT, C_DUMP, C_PIN, C_UNPIN, C_PEEK };

// `pin`: memory written again after every Swap until `unpin` (forced race results, docs/research/port-testing.md
// "Unlocks and forced results"), like $B3_POKE's held ranges but started and stopped by the script
struct Pin {
    unsigned va, value;
    int size;
    uint32_t rewrites;   // Swaps on which the game had changed the value since the last write
};
std::vector<Pin> s_pins;
struct Cmd {
    CmdKind kind;
    int line = 0;
    std::string text, name;
    std::vector<Atom> conds;
    int button = -1;
    uint32_t pad = 0, hold = 6, n = 0, every = 0, tries = 0, timeout = 0;
    unsigned va = 0, value = 0;
    int size = 4, dec = -1, inc = -1;
    bool until = false;
};
std::vector<Cmd> s_cmds;
int s_state = -1;           // -1 not parsed, 0 off, 1 running, 2 finished (stay)
size_t s_pc;
uint32_t s_stepStart;       // frame the current command began
bool s_stepBegun;
uint32_t s_pressAt, s_pressesDone;   // press-until: frame of the last press, presses so far
uint32_t s_cursorNext, s_cursorTaps, s_cursorEqual;
uint32_t s_shotNext, s_shotsDone;
uint32_t s_defaultTimeout = 3600;
bool s_stay;
unsigned s_stepScreen, s_stepFlow;
unsigned s_fileSeq, s_stepFileSeq;
std::vector<std::pair<unsigned, std::string>> s_files;   // (sequence, lower-case name), the last 256

// race clock (as window.cpp's `r<step>:` input): the world clock went back = a race (re)started
float s_lastWorld;
bool s_raceSeen;
uint32_t RaceStep()
{
    float t;
    memcpy(&t, (void *)(size_t)kWorldTime, 4);
    return s_raceSeen ? (uint32_t)(t * 60.0f + 0.5f) : 0;
}

int FindButton(const std::string &s)
{
    for (size_t i = 0; i < sizeof kButtons / sizeof kButtons[0]; i++)
        if (s == kButtons[i].name)
            return (int)i;
    return -1;
}

bool ParseVaSize(const std::string &s, unsigned *va, int *size)
{
    if (s == "mpchoice") {              // the merged main menu's LOCAL / ONLINE cursor (port/frontend/mpmenu.cpp)
        *va = (unsigned)(size_t)PortMpChoiceCursor();
        *size = 2;
        return true;
    }
    char *end;
    *va = strtoul(s.c_str(), &end, 16);
    *size = 4;
    if (*end == '/')
        *size = atoi(end + 1);
    return *va >= 0x10000 && (*size == 1 || *size == 2 || *size == 4);
}

unsigned ParseNum(const char *s) { return strtoul(s, NULL, 0); }

unsigned ScreenValue(const std::string &v)
{
    if (v == "mpchoice")                // the merged main menu's LOCAL / ONLINE screen (a port screen object)
        return (unsigned)(size_t)PortMpChoiceScreen();
    if (!v.empty() && v[0] == '+')
        return kScreenMgr + strtoul(v.c_str() + 1, NULL, 16);
    return strtoul(v.c_str(), NULL, 16);
}

bool ParseAtom(const std::string &tok, Atom *a)
{
    auto starts = [&](const char *p) { return tok.compare(0, strlen(p), p) == 0; };
    if (starts("screen!=")) { a->kind = A_SCREEN_NE; a->value = ScreenValue(tok.substr(8)); return true; }
    if (starts("screen=")) { a->kind = A_SCREEN; a->value = ScreenValue(tok.substr(7)); return true; }
    if (tok == "screenchanged") { a->kind = A_SCREEN_CHANGED; return true; }
    if (starts("task=")) {
        a->kind = A_TASK;
        std::string v = tok.substr(5);
        for (const auto &t : kTasks)
            if (v == t.name) { a->value = t.addr; return true; }
        a->value = strtoul(v.c_str(), NULL, 16);
        return a->value != 0;
    }
    if (starts("phase=")) { a->kind = A_PHASE; a->value = ParseNum(tok.c_str() + 6); return true; }
    if (starts("flow=")) { a->kind = A_FLOW; a->value = strtoul(tok.c_str() + 5, NULL, 16); return true; }
    if (tok == "flowchanged") { a->kind = A_FLOW_CHANGED; return true; }
    if (tok == "pause") { a->kind = A_PAUSE; return true; }
    if (tok == "nopause") { a->kind = A_NOPAUSE; return true; }
    if (tok == "hud") { a->kind = A_HUD; return true; }
    if (tok == "hudhidden") { a->kind = A_HUDHIDDEN; return true; }
    if (starts("racestep>=")) { a->kind = A_RACESTEP; a->value = ParseNum(tok.c_str() + 10); return true; }
    if (starts("steps>=")) { a->kind = A_STEPS; a->value = ParseNum(tok.c_str() + 7); return true; }
    if (starts("frame>=")) { a->kind = A_FRAME; a->value = ParseNum(tok.c_str() + 7); return true; }
    if (starts("after=")) { a->kind = A_AFTER; a->value = ParseNum(tok.c_str() + 6); return true; }
    if (starts("file:")) {
        a->kind = A_FILE;
        a->text = tok.substr(5);
        for (auto &c : a->text)
            c = (char)tolower((unsigned char)c);
        return !a->text.empty();
    }
    if (starts("memchanged:")) { a->kind = A_MEMCHANGED; return ParseVaSize(tok.substr(11), &a->va, &a->size); }
    if (starts("mem:")) {
        a->kind = A_MEM;
        static const char *kOps[] = {"==", "!=", ">=", "<=", ">", "<"};
        std::string body = tok.substr(4);
        for (int op = 0; op < 6; op++) {
            size_t at = body.find(kOps[op]);
            if (at != std::string::npos) {
                a->op = op;
                a->value = ParseNum(body.c_str() + at + strlen(kOps[op]));
                return ParseVaSize(body.substr(0, at), &a->va, &a->size);
            }
        }
        return false;
    }
    return false;
}

void Fail(const Cmd &c, const char *why)
{
    fprintf(stderr, "deburn3: script FAIL line %d: %s (%s; frame %lu, screen %08X, task %08X, flow %08X)\n", c.line,
            c.text.c_str(), why, (unsigned long)PortFrameNumber(), Rd(kCurrentScreen), Rd(kGameCurrent),
            Rd(kMenuFlowState));
    fflush(stderr);
    PortExitRun(3);
}

bool ParseScript(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "deburn3: B3_TESTSCRIPT: cannot open %s\n", path);
        return false;
    }
    char buf[1024];
    int line = 0;
    bool ok = true;
    while (fgets(buf, sizeof buf, f)) {
        line++;
        if (char *h = strchr(buf, '#'))
            *h = 0;
        std::vector<std::string> t;
        for (char *tok = strtok(buf, " \t\r\n"); tok; tok = strtok(NULL, " \t\r\n"))
            t.push_back(tok);
        if (t.empty())
            continue;
        Cmd c;
        c.line = line;
        for (size_t i = 0; i < t.size(); i++)
            c.text += (i ? " " : "") + t[i];
        const std::string &k = t[0];
        bool bad = false;
        // the optional `pad <n>` and keyword arguments
        auto takeKw = [&](const char *kw, uint32_t *out) {
            for (size_t i = 1; i + 1 < t.size(); i++)
                if (t[i] == kw) {
                    *out = (uint32_t)ParseNum(t[i + 1].c_str());
                    t.erase(t.begin() + i, t.begin() + i + 2);
                    return true;
                }
            return false;
        };
        auto conds = [&](size_t from) {
            for (size_t i = from; i < t.size(); i++) {
                Atom a;
                if (!ParseAtom(t[i], &a)) {
                    fprintf(stderr, "deburn3: B3_TESTSCRIPT line %d: unknown condition '%s'\n", line, t[i].c_str());
                    bad = true;
                }
                c.conds.push_back(a);
            }
        };
        if (k == "mark" && t.size() >= 2) { c.kind = C_MARK; c.name = t[1]; }
        else if (k == "wait") {
            c.kind = C_WAIT;
            takeKw("timeout", &c.timeout);
            conds(1);
            bad |= c.conds.empty();
        } else if (k == "frames" && t.size() == 2) { c.kind = C_FRAMES; c.n = ParseNum(t[1].c_str()); }
        else if (k == "press" && t.size() >= 2) {
            c.kind = C_PRESS;
            takeKw("pad", &c.pad);
            takeKw("every", &c.every);
            takeKw("tries", &c.tries);
            takeKw("timeout", &c.timeout);
            std::string b = t[1];
            size_t colon = b.find(':');
            if (colon != std::string::npos) {
                c.hold = ParseNum(b.c_str() + colon + 1);
                b = b.substr(0, colon);
            }
            c.button = FindButton(b);
            bad |= c.button < 0;
            if (t.size() > 2) {
                bad |= t[2] != "until";
                c.until = true;
                conds(3);
                bad |= c.conds.empty();
            }
            if (!c.every) c.every = 90;
            if (!c.tries) c.tries = 8;
        } else if (k == "hold" && t.size() >= 3) {
            c.kind = C_HOLD;
            takeKw("pad", &c.pad);
            c.button = FindButton(t[1]);
            c.n = ParseNum(t[2].c_str());
            bad |= c.button < 0;
        } else if (k == "release" && t.size() >= 2) {
            c.kind = C_RELEASE;
            takeKw("pad", &c.pad);
            c.button = t[1] == "all" ? -2 : FindButton(t[1]);
            bad |= c.button == -1;
        } else if (k == "cursor" && t.size() == 5) {
            c.kind = C_CURSOR;
            bad |= !ParseVaSize(t[1], &c.va, &c.size);
            c.value = ParseNum(t[2].c_str());
            c.dec = FindButton(t[3]);
            c.inc = FindButton(t[4]);
            bad |= c.dec < 0 || c.inc < 0;
        } else if (k == "shot" && t.size() >= 2) {
            c.kind = C_SHOT;
            c.name = t[1];
            c.n = t.size() > 2 ? ParseNum(t[2].c_str()) : 1;
            c.every = t.size() > 3 ? ParseNum(t[3].c_str()) : 2;
            if (!c.n) c.n = 1;
            if (!c.every) c.every = 1;
        } else if (k == "poke" && t.size() == 3) {
            c.kind = C_POKE;
            bad |= !ParseVaSize(t[1], &c.va, &c.size);
            c.value = ParseNum(t[2].c_str());
        } else if (k == "pin" && t.size() == 3) {
            c.kind = C_PIN;
            bad |= !ParseVaSize(t[1], &c.va, &c.size);
            c.value = ParseNum(t[2].c_str());
        } else if (k == "unpin" && t.size() == 2) {
            c.kind = C_UNPIN;
            if (t[1] == "all")
                c.va = 0;
            else
                bad |= !ParseVaSize(t[1], &c.va, &c.size);
        } else if (k == "hash" && t.size() == 3) { c.kind = C_HASH; c.name = t[1]; c.text = t[2]; }
        else if (k == "log") { c.kind = C_LOG; c.name = c.text.size() > 4 ? c.text.substr(4) : ""; }
        else if (k == "peek" && t.size() == 2) { c.kind = C_PEEK; bad |= !ParseVaSize(t[1], &c.va, &c.size); }
        else if (k == "dump" && t.size() == 2) { c.kind = C_DUMP; c.name = t[1]; }
        else if (k == "timeout" && t.size() == 2) { c.kind = C_TIMEOUT; c.n = ParseNum(t[1].c_str()); }
        else if (k == "stay") c.kind = C_STAY;
        else if (k == "exit") { c.kind = C_EXIT; c.n = t.size() > 1 ? ParseNum(t[1].c_str()) : 0; }
        else bad = true;
        if (bad) {
            fprintf(stderr, "deburn3: B3_TESTSCRIPT line %d: cannot parse '%s'\n", line, c.text.c_str());
            ok = false;
            continue;
        }
        s_cmds.push_back(c);
    }
    fclose(f);
    fprintf(stderr, "deburn3: test script %s: %u commands%s\n", path, (unsigned)s_cmds.size(), ok ? "" : " (ERRORS)");
    return ok;
}

bool Holds(const Atom &a)
{
    switch (a.kind) {
    case A_SCREEN: return Rd(kCurrentScreen) == a.value;
    case A_SCREEN_NE: return Rd(kCurrentScreen) != a.value;
    case A_SCREEN_CHANGED: return Rd(kCurrentScreen) != s_stepScreen && Rd(kCurrentScreen) != 0;
    case A_TASK: return Rd(kGameCurrent) == a.value;
    case A_PHASE: return Rd(kScreenPhase) == a.value;
    case A_FLOW: return Rd(kMenuFlowState) == a.value;
    case A_FLOW_CHANGED: return Rd(kMenuFlowState) != s_stepFlow;
    case A_PAUSE: return (int)Rd(kFeLocalPlayer) != -1;
    case A_NOPAUSE: return (int)Rd(kFeLocalPlayer) == -1;
    case A_HUD: { unsigned v; ReadMem(kHudHidden, 1, &v); return v == 0; }
    case A_HUDHIDDEN: { unsigned v; ReadMem(kHudHidden, 1, &v); return v != 0; }
    case A_RACESTEP: return s_raceSeen && RaceStep() >= a.value;
    case A_STEPS: return Rd(kFrameCount) >= a.value;
    case A_FRAME: return PortFrameNumber() >= a.value;
    case A_AFTER: return PortFrameNumber() - s_stepStart >= a.value;
    case A_FILE:
        for (const auto &f : s_files)
            if (f.first > s_stepFileSeq && f.second.find(a.text) != std::string::npos)
                return true;
        return false;
    case A_MEM: {
        unsigned v;
        if (!ReadMem(a.va, a.size, &v))
            return false;
        switch (a.op) {
        case 0: return v == a.value;
        case 1: return v != a.value;
        case 2: return v >= a.value;
        case 3: return v <= a.value;
        case 4: return v > a.value;
        default: return v < a.value;
        }
    }
    case A_MEMCHANGED: { unsigned v; ReadMem(a.va, a.size, &v); return v != a.base; }
    }
    return false;
}

bool AllHold(const Cmd &c)
{
    for (const auto &a : c.conds)
        if (!Holds(a))
            return false;
    return true;
}

void Press(uint32_t pad, int button, uint32_t frames)
{
    s_holds.push_back({pad, button, PortFrameNumber() + frames});
}

void BeginStep(Cmd &c)
{
    s_stepStart = PortFrameNumber();
    s_stepScreen = Rd(kCurrentScreen);
    s_stepFlow = Rd(kMenuFlowState);
    s_stepFileSeq = s_fileSeq;
    for (auto &a : c.conds)
        if (a.kind == A_MEMCHANGED)
            ReadMem(a.va, a.size, &a.base);
    s_pressesDone = 0;
    s_pressAt = 0;
    s_cursorTaps = s_cursorEqual = 0;
    s_cursorNext = s_stepStart;
    s_shotsDone = 0;
    s_shotNext = s_stepStart;
    s_stepBegun = true;
}

// Runs commands until one has to wait for later frames; returns false when the script ended
bool Step()
{
    uint32_t f = PortFrameNumber();
    while (s_pc < s_cmds.size()) {
        Cmd &c = s_cmds[s_pc];
        if (!s_stepBegun)
            BeginStep(c);
        uint32_t waited = f - s_stepStart;
        uint32_t timeout = c.timeout ? c.timeout : s_defaultTimeout;
        bool done = true;
        switch (c.kind) {
        case C_MARK:
            fprintf(stderr, "deburn3: script mark %s frame %lu steps %u racestep %u\n", c.name.c_str(),
                    (unsigned long)f, Rd(kFrameCount), RaceStep());
            break;
        case C_WAIT:
            if (!AllHold(c)) {
                if (waited >= timeout)
                    Fail(c, "timeout");
                done = false;
            }
            break;
        case C_FRAMES:
            done = waited >= c.n;
            break;
        case C_PRESS:
            if (!c.until) {
                if (waited == 0)
                    Press(c.pad, c.button, c.hold);
                done = waited >= c.hold + 6;
                break;
            }
            // press-until-accepted: the condition is checked from the press on (also during the hold)
            if (s_pressesDone > 0 && AllHold(c)) {
                fprintf(stderr, "deburn3: script press %s accepted after %u press%s (frame %lu)\n",
                        kButtons[c.button].name, s_pressesDone, s_pressesDone == 1 ? "" : "es", (unsigned long)f);
                break;
            }
            if (s_pressesDone == 0 || f - s_pressAt >= c.every) {
                if (s_pressesDone >= c.tries)
                    Fail(c, "not accepted");
                Press(c.pad, c.button, c.hold);
                s_pressAt = f;
                s_pressesDone++;
            }
            done = false;
            break;
        case C_HOLD:
            s_holds.push_back({c.pad, c.button, c.n ? f + c.n : 0xFFFFFFFFu});
            break;
        case C_RELEASE:
            for (size_t i = 0; i < s_holds.size();)
                if (s_holds[i].pad == c.pad && (c.button == -2 || s_holds[i].button == c.button))
                    s_holds.erase(s_holds.begin() + i);
                else
                    i++;
            break;
        case C_CURSOR: {
            done = false;
            if (f < s_cursorNext)
                break;
            unsigned v;
            ReadMem(c.va, c.size, &v);
            if (v == c.value) {
                if (++s_cursorEqual >= 2) {
                    done = true;
                    break;
                }
                s_cursorNext = f + 12;
                break;
            }
            s_cursorEqual = 0;
            if (s_cursorTaps >= 12)
                Fail(c, "cursor did not reach the value");
            Press(c.pad, v < c.value ? c.inc : c.dec, 5);
            s_cursorTaps++;
            s_cursorNext = f + 24;
            break;
        }
        case C_SHOT:
            done = false;
            if (f >= s_shotNext) {
                char name[160];
                if (c.n > 1)
                    snprintf(name, sizeof name, "%s.%u", c.name.c_str(), s_shotsDone);
                else
                    snprintf(name, sizeof name, "%s", c.name.c_str());
                PortScreenshotNamed(name);
                s_shotsDone++;
                s_shotNext = f + c.every;
                done = s_shotsDone >= c.n;
            }
            break;
        case C_POKE:
            if (!WriteMem(c.va, c.size, c.value))
                Fail(c, "poke faulted");
            fprintf(stderr, "deburn3: script poke %08X/%d = %X\n", c.va, c.size, c.value);
            break;
        case C_PIN: {
            unsigned old = 0;
            ReadMem(c.va, c.size, &old);
            if (!WriteMem(c.va, c.size, c.value))
                Fail(c, "pin faulted");
            size_t i = 0;
            while (i < s_pins.size() && s_pins[i].va != c.va)
                i++;
            if (i == s_pins.size())
                s_pins.push_back({c.va, c.value, c.size, 0});
            else
                s_pins[i] = {c.va, c.value, c.size, 0};
            fprintf(stderr, "deburn3: script pin %08X/%d = %X (was %X)\n", c.va, c.size, c.value, old);
            break;
        }
        case C_UNPIN:
            for (size_t i = 0; i < s_pins.size();)
                if (!c.va || s_pins[i].va == c.va) {
                    fprintf(stderr, "deburn3: script unpin %08X (the game changed it on %u Swaps)\n", s_pins[i].va,
                            s_pins[i].rewrites);
                    s_pins.erase(s_pins.begin() + i);
                } else {
                    i++;
                }
            break;
        case C_HASH: {
            unsigned h = 2166136261u;
            for (const char *p = c.text.c_str(); *p;) {
                char *e;
                unsigned va = strtoul(p, &e, 16), len = 0;
                if (*e == ':')
                    len = strtoul(e + 1, &e, 0);
                for (unsigned i = 0; i < len; i++) {
                    unsigned b;
                    ReadMem(va + i, 1, &b);
                    h = (h ^ b) * 16777619u;
                }
                p = e;
                while (*p == ',')
                    p++;
                if (e == p && !*p)
                    break;
            }
            fprintf(stderr, "deburn3: script hash %s %08X frame %lu\n", c.name.c_str(), h, (unsigned long)f);
            break;
        }
        case C_LOG:
            fprintf(stderr, "deburn3: script log %s\n", c.name.c_str());
            break;
        case C_PEEK: {
            unsigned v = 0;
            ReadMem(c.va, c.size, &v);
            float fv;
            memcpy(&fv, &v, 4);
            fprintf(stderr, "deburn3: script peek %08X/%d = %X (%u, %g) frame %lu\n", c.va, c.size, v, v,
                    c.size == 4 ? (double)fv : 0.0, (unsigned long)f);
            break;
        }
        case C_DUMP: {   // the game's data range, as $B3_STATEDUMP (port/render/interp.cpp) writes it
            char name[160];
            snprintf(name, sizeof name, "dump_%s.bin", c.name.c_str());
            if (FILE *fp = fopen(name, "wb")) {
                fwrite((const void *)0x3B2360, 1, 0x759000 - 0x3B2360, fp);
                fclose(fp);
                fprintf(stderr, "deburn3: script dump %s frame %lu\n", name, (unsigned long)f);
            }
            break;
        }
        case C_TIMEOUT:
            s_defaultTimeout = c.n;
            break;
        case C_STAY:
            s_stay = true;
            break;
        case C_EXIT:
            fprintf(stderr, "deburn3: script exit %u frame %lu\n", c.n, (unsigned long)f);
            fflush(stderr);
            PortExitRun((int)c.n);
            break;
        }
        if (!done)
            return true;
        s_pc++;
        s_stepBegun = false;
    }
    return false;
}

// $B3_EVENTS: the game's own events, as they change
int s_events = -1;
void LogEvents()
{
    static bool s_init;
    static unsigned s_screen, s_task, s_flow, s_pause, s_hud, s_mode, s_phase;
    uint32_t f = PortFrameNumber();
    unsigned screen = Rd(kCurrentScreen), task = Rd(kGameCurrent), flow = Rd(kMenuFlowState),
             pause = Rd(kFeLocalPlayer), mode = Rd(kGameMode), phase = Rd(kScreenPhase), hud;
    ReadMem(kHudHidden, 1, &hud);
    float world;
    memcpy(&world, (void *)(size_t)kWorldTime, 4);
    if (world < s_lastWorld) {
        s_raceSeen = true;
        if (s_events > 0)
            fprintf(stderr, "deburn3: event frame %lu race clock reset (%.3f -> %.3f)\n", (unsigned long)f,
                    (double)s_lastWorld, (double)world);
    }
    s_lastWorld = world;
    if (s_events <= 0)
        return;
    if (!s_init || screen != s_screen) {
        if (screen >= kScreenMgr && screen < kScreenMgr + 0x10000)
            fprintf(stderr, "deburn3: event frame %lu screen +0x%X (vtable %08X)\n", (unsigned long)f,
                    screen - kScreenMgr, Rd(screen));
        else
            fprintf(stderr, "deburn3: event frame %lu screen %08X\n", (unsigned long)f, screen);
    }
    if (!s_init || task != s_task) {
        const char *name = "?";
        for (const auto &t : kTasks)
            if (t.addr == task)
                name = t.name;
        fprintf(stderr, "deburn3: event frame %lu task %s (%08X)\n", (unsigned long)f, name, task);
    }
    if (!s_init || flow != s_flow)
        fprintf(stderr, "deburn3: event frame %lu flow %08X\n", (unsigned long)f, flow);
    if (!s_init || pause != s_pause)
        fprintf(stderr, "deburn3: event frame %lu pause %d\n", (unsigned long)f, (int)pause);
    if (!s_init || hud != s_hud)
        fprintf(stderr, "deburn3: event frame %lu hud %s\n", (unsigned long)f, hud ? "hidden" : "shown");
    if (!s_init || mode != s_mode)
        fprintf(stderr, "deburn3: event frame %lu mode %u\n", (unsigned long)f, mode);
    if (s_events > 1 && (!s_init || phase != s_phase))
        fprintf(stderr, "deburn3: event frame %lu phase %u\n", (unsigned long)f, phase);
    s_screen = screen;
    s_task = task;
    s_flow = flow;
    s_pause = pause;
    s_hud = hud;
    s_mode = mode;
    s_phase = phase;
    s_init = true;
}

// $B3_FRAMETIME
FILE *s_ft;
int s_ftState = -1;
LARGE_INTEGER s_ftFreq, s_ftBase, s_ftLast;
uint32_t s_ftRows;

} // namespace

bool PortTestScriptActive()
{
    if (s_state < 0) {
        s_state = 0;
        if (const char *p = getenv("B3_TESTSCRIPT"))
            s_state = ParseScript(p) ? 1 : 0;
        if (getenv("B3_TESTSCRIPT") && !s_state) {
            fprintf(stderr, "deburn3: script FAIL line 0: the script does not parse\n");
            fflush(stderr);
            PortExitRun(3);
        }
    }
    return s_state > 0;
}

extern "C" void PortOnlineFrame(void);   // port/online/xonline.cpp ($B3_ONLINE_NETLOG diagnostics)

void PortTestScriptFrame()
{
    PortOnlineFrame();
    if (s_events < 0) {
        const char *e = getenv("B3_EVENTS");
        s_events = e ? atoi(e) : (getenv("B3_TESTSCRIPT") ? 1 : 0);
    }
    LogEvents();
    if (!PortTestScriptActive())
        return;
    for (Pin &p : s_pins) {   // held pokes: the game's own writes since the last Swap are overwritten
        unsigned cur = 0;
        if (ReadMem(p.va, p.size, &cur) && cur != (p.size == 4 ? p.value : p.value & ((1u << (8 * p.size)) - 1)))
            p.rewrites++;
        WriteMem(p.va, p.size, p.value);
    }
    if (s_state != 1)
        return;
    uint32_t f = PortFrameNumber();
    for (size_t i = 0; i < s_holds.size();)   // expired presses
        if (s_holds[i].until <= f)
            s_holds.erase(s_holds.begin() + i);
        else
            i++;
    if (!Step()) {
        fprintf(stderr, "deburn3: script done frame %lu\n", (unsigned long)f);
        fflush(stderr);
        if (!s_stay)
            PortExitRun(0);
        s_state = 2;
    }
    if (s_ft)
        fflush(s_ft);
}

void PortTestScriptPad(uint32_t port, PortPadState *out)
{
    if (s_state <= 0)
        return;
    for (const auto &h : s_holds) {
        if (h.pad != port)
            continue;
        const auto &b = kButtons[h.button];
        out->buttons |= (uint16_t)b.digital;
        if (b.analog >= 0)
            out->analog[b.analog] = 255;
        else if (b.analog == -2)
            out->thumbLX = -32767;
        else if (b.analog == -3)
            out->thumbLX = 32767;
        else if (b.analog == -4)
            out->thumbLY = 32767;
        else if (b.analog == -5)
            out->thumbLY = -32767;
    }
}

void PortTestScriptFileOpened(const char *name)
{
    if (!name)
        return;
    std::string s(name);
    for (auto &c : s)
        c = (char)tolower((unsigned char)c);
    s_files.push_back({++s_fileSeq, s});
    if (s_files.size() > 256)
        s_files.erase(s_files.begin());
    if (s_events > 1)
        fprintf(stderr, "deburn3: event frame %lu file %s\n", (unsigned long)PortFrameNumber(), name);
}

// $B3_FRAMETIME=<csv>: present,frame,steps,extra,t_ms,dt_ms,blanks (QueryPerformanceCounter, the real clock; blanks =
// the vertical blanks the game asked this Swap to wait: 2 in its 30 Hz mode; flushed once per simulation frame)
void PortFrameTimePresent(bool extra)
{
    if (s_ftState < 0) {
        s_ftState = 0;
        if (const char *p = getenv("B3_FRAMETIME")) {
            s_ft = fopen(p, "w");
            if (s_ft) {
                s_ftState = 1;
                fprintf(s_ft, "present,frame,steps,extra,t_ms,dt_ms,blanks\n");
                QueryPerformanceFrequency(&s_ftFreq);
                QueryPerformanceCounter(&s_ftBase);
                s_ftLast = s_ftBase;
            }
        }
    }
    if (s_ftState != 1)
        return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    double t = (double)(now.QuadPart - s_ftBase.QuadPart) * 1000.0 / (double)s_ftFreq.QuadPart;
    double dt = (double)(now.QuadPart - s_ftLast.QuadPart) * 1000.0 / (double)s_ftFreq.QuadPart;
    s_ftLast = now;
    fprintf(s_ft, "%u,%lu,%u,%d,%.3f,%.3f,%u\n", ++s_ftRows, (unsigned long)PortFrameNumber(), Rd(kFrameCount),
            extra ? 1 : 0, t, dt, PortBlanksPerSwap());
}

void PortFrameTimeFlush()
{
    if (s_ft)
        fflush(s_ft);
}
