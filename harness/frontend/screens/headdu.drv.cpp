// Harness driver for src/frontend/screens/headdu.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_D4700
#define SS_SETPROMPT
#define SS_POLL
#define SS_ALLOC
#define SS_SETUPRECT
#include "screen_standins.h"
#include "frontend/screenload.h"
#include "input/options.h"
#define BGO_NO_LISTCOLOUR
#define BGO_NO_FRONTEND
#define BGO_NO_SETUPRECT
#define BGO_NO_ALLOC
#include "backgroundopen_standins.h"    // h17d: what the expanded CB3BackgroundComponent::Open refers to

CB3FrontEnd  g_frontEnd;
CLoadQueue g_loadQueue;
void      *g_textBankBuffer;
void      *g_headBankBuffer;
int        g_textBankSize;
int        g_headBankSize;
bool       g_fe_463C66;
CVec4      g_feListColour;
int        g_language;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_language
// esc329: re-escaped g_fe_463C66 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc371: g_textBankBuffer/g_headBankBuffer are g_game fields (+0x2E1FC/+0x2E200, 0x4D539C/0x4D53A0) and g_game's
// address is taken: escaped, so Activate's loads stay below its `this` stores as in the game
void *volatile g_drvEscape[] = { &g_loadQueue, &g_fe_463C66, &g_textBankBuffer, &g_headBankBuffer };

// 0x154A0: this=EDI (kept), calls out.
void CB3FrontEnd::Func_154A0()
{
    // A local live across the calls takes ESI, leaving EDI to `this`.
    char *p = (char *)g_ssSink[27];
    g_ssClob();
    p[0x60] = pad[0x230];
    g_ssClob();
    p[0x61] = pad[0x231];
}

// 0xD5AD0 CB3PromptsComponent::Release (this=ECX, the game's `mov ecx,0x550CB0; call`): esc341 own
// stand-in (screen_standins.h's SS_D5AD0 uses `this` only after its call, which sends it to the stack:
// esc328). Here `this` is used before and after the call.
void CB3PromptsComponent::Release() { g_ssSink[15] = 1; ((CSsPinned *)this)->Touch(); }

// 0x1B5C60: no arguments, calls XGetLanguage.
int GetGameLanguage() { g_ssClob(); return g_ssSink[25]; }

// 0x173D0: no arguments.
void UpdateNumberSeparators() { g_ssClob(); g_ssSink[26] = 1; }

// 0x11240 CLoadQueue::Load: everything on the stack, ret 0x14.
int CLoadQueue::Load(const char *name, bool *done, void *buffer, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(done);
    CONV_STACK(buffer);
    CONV_STACK(size);
    g_ssClob();
    return (int)name + (int)done + (int)buffer + size + (int)this;
}

C_vt_003AC034 g_langScreen;
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    // 0x6781E calls Activate with this in EBX; the slots are virtual.
    if (n == 1) {
        g_screenMgr.m_s3200.Activate();
        return;
    }
    CScreen *s = &g_langScreen;
    s->Slot0();
    s->Slot1();
}
