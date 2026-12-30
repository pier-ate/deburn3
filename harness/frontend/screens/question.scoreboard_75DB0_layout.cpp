// Stand-ins for the callees and data of 0x759F0 LayoutResultCells (p458_fe, src/frontend/screens/scoreboard.cpp).
// The real operator= (0x75950) and the CFeTextRecord tables are in the driver / the source file.
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
#include "core/inobject.h"
#include "frontend/online/boardinput.h"
#include "frontend/widgetmgr.h"
#include "frontend/fetextrecord.h"
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "score/crashmessage.h"
#include "gamemodes/modetext.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_lyClob)();
static const void *volatile g_lyEsc;
static volatile int g_lySink[8];

// 0x8A0E0 InitBoardLayout: no arguments, an aligned frame.
void InitBoardLayout() { ASM_OPAQUE(); g_lySink[0] = 1; g_lyClob(); }
// 0x589E0 FormatInt: value=EAX, dst/fmt on the stack (caller pops); calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_lySink[1] = *value + 1;
    g_lyClob();
    g_lyEsc = dst;
    g_lyEsc = fmt;
}
// 0x2C080 FormatWithText: name=ECX (a reference), dst/fmt on the stack (caller pops); calls out.
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_lySink[2] = 1 << (int)&name;      // the shift count pins name to ECX, as the game passes it (esc251, ddc)
    g_lyEsc = name.text;
    g_lyClob();
    g_lyEsc = dst;
    g_lyEsc = fmt;
}
// 0x8A340 / 0x8A610: only their addresses are stored.
struct SPromptOwner;
struct SPromptText;
void DrawPromptText(const CVec2 *anchor, const CVec2 *maxSize, unsigned short *buf, const SPromptOwner *owner,
                    const SPromptText *text)
{
    g_lySink[3] = (int)anchor + (int)maxSize + (int)buf + (int)owner + (int)text;
    g_lyClob();
}
void FeTextBoxSize(CVec2 *out, int unused, SFeTextBox *box) { g_lySink[4] = (int)out + (int)box; g_lyClob(); }
// 0xECB60 (this and five arguments on the stack, a=EAX, b=ECX, ret 0x18) / 0xED6C0 (this on the stack, ret 4).
bool CB3TableComponent::PrepareRowBackgrounds(const CVec2 *c, const CVec2 *b, int a, const CVec2 *d, bool flag, const void *e, CFeSpriteDef **f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    g_lySink[6] = a;
    g_lySink[5] = 1 << (int)b;          // the shift count pins b to ECX (a=EAX, b=ECX in the game; esc251, ddc)
    g_lyClob();
    g_lySink[6] = (int)c + (int)d + flag + (int)e + (int)f;
    return true;
}
// The game's 0xED6C0 never reads its stacked `this` (it works on g_widgetMgr's table directly; esc251, ddc).
void CB3TableComponent::FitToText() { CONV_STACK_THIS(); g_lySink[7] = 1; g_lyClob(); }

// The session's mode object: a vtable of slot stand-ins (this=ECX).
static int __fastcall ModeSlot6(void *self) { g_lySink[0] += (int)self; g_lyClob(); return g_lySink[1]; }
static bool __fastcall ModeSlot38(void *self) { g_lySink[0] += (int)self; g_lyClob(); return g_lySink[2] != 0; }
static bool __fastcall ModeSlot40(void *self) { g_lySink[0] += (int)self + 1; g_lyClob(); return g_lySink[3] != 0; }
static int __fastcall ModeSlot62(void *self) { g_lySink[0] += (int)self + 2; g_lyClob(); return g_lySink[4]; }
static void *g_modeVtable[64];
struct SModeObj { void **vt; };
static SModeObj g_modeObj;
struct SSessionStandin { char pad[0x1B8]; SModeObj *mode; char pad2[0x100]; };
static SSessionStandin g_sessionStandin;
static void SetupSession()
{
    g_modeVtable[6] = ModeSlot6;
    g_modeVtable[38] = ModeSlot38;
    g_modeVtable[40] = ModeSlot40;
    g_modeVtable[62] = ModeSlot62;
    g_modeObj.vt = g_modeVtable;
    g_sessionStandin.mode = &g_modeObj;
    ((void **)&g_sessionStandin)[0] = g_modeVtable;        // the session's own vtable (slot 6)
}
static int g_setupDummy = (SetupSession(), 0);

// Raw storage for the net session (CLobbyClient inside has virtuals).
extern "C" char g_netSessionStorage[sizeof(CNetSession)];
char g_netSessionStorage[sizeof(CNetSession)];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")

#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0
CFeSpriteDef *g_feBoardBars[10];
extern float g_fe_56AA74;  extern float g_fe_56AA6C;  extern float g_fe_56AA44;  extern float g_fe_56AA20;
extern UTF16 g_feBoardTexts[9][5][35];    // f40b: defined in scoreboard.drv.cpp; the score cell's text is [0][2] (was g_fe_467AB4)
struct SResultStyle { CVec4 colour; CVec2 pivot; CVec2 scale; float height; int font; const UTF16 *text; int style, m_30; };
extern struct SBoardStyle g_feBoardStyles[];  // 0x0056D6B0
#define g_feBoardScoreStyle IN_OBJECT(g_feBoardStyles, 0x80, SResultStyle *)  // 0x0056D730
SFeStyle g_feBoardStyleTemplate;
struct SCellCb { void *draw; void *size; CFeTextRecord *rec; };
SFeBoardCell g_feBoardCells[9][5];             // esc491: the shared type (frontend/online/boardinput.h)
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_feBoardStyleTemplate
// m15w: 0x56D890 is g_feBoardRecordTemplate.m_40 (scoreboard.drv.cpp), no global of its own
void *volatile g_lyEscape[] = { g_feBoardTexts, &g_feBoardScoreStyle, g_feBoardCells, &g_numLocalRacers,
                                &g_feBoardBars };
// The board box metrics are written by name elsewhere in the game, never through a pointer: the game loads
// each once in 0x759F0 and keeps it across the stores through `screen`. Written here so they aren't constants
// (esc251, as decompdecomp's harness; they were escaped before).
static void SetupBoxMetrics()
{
    g_fe_56AA20 = (float)g_lySink[0];
    g_fe_56AA44 = (float)g_lySink[1];
    g_fe_56AA74 = (float)g_lySink[2];
    g_fe_56AA6C = (float)g_lySink[3];
}
static int g_setupDummy2 = (SetupBoxMetrics(), 0);
SFeBoardTrack g_feBoardTracks[14];
void *volatile g_lyEscape2[] = { g_feBoardTracks };
