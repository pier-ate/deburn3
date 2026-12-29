// Harness driver for src/frontend/screens/languageselect.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_D4700
#define SS_SETPROMPT
#define SS_POLL
#define SS_ALLOC
#define SS_SETUPRECT
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/screenload.h"
#include "input/options.h"
#define BGO_NO_LISTCOLOUR
#define BGO_NO_FRONTEND
#define BGO_NO_SETUPRECT
#define BGO_NO_ALLOC
#include "backgroundopen_standins.h"    // h17d: what the expanded CB3BackgroundComponent::Open refers to

#define g_textBankBuffer IN_OBJECT(g_game, 0x2e1fc, void **)  // 0x004D539C
#define g_headBankBuffer IN_OBJECT(g_game, 0x2e200, void **)  // 0x004D53A0
#include "gamemodes/memorymanagerxbox.h"
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (p8x)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
int        g_language;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_language
// m18w: 0x463C66 is g_eventRequest.m_176, no global of its own (the game takes the request's address)
CEventRequest g_eventRequest;
// esc371: g_textBankBuffer/g_headBankBuffer are g_game fields (+0x2E1FC/+0x2E200, 0x4D539C/0x4D53A0) and g_game's
// address is taken: escaped, so Activate's loads stay below its `this` stores as in the game
void *volatile g_drvEscape[] = { &g_loadQueue, &g_eventRequest, &g_textBankBuffer, &g_headBankBuffer };

// 0x154A0: this=EDI (kept), calls out.
void CB3FrontEnd::CloseMovie()
{
    // A local live across the calls takes ESI, leaving EDI to `this`.
    char *p = (char *)g_ssSink[27];
    g_ssClob();
    p[0x60] = ((char *)this)[0x234];
    g_ssClob();
    p[0x61] = ((char *)this)[0x235];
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

CB3LanguageSelectPage g_langScreen;
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    // 0x6781E calls Activate with this in EBX; the slots are virtual.
    if (n == 1) {
        g_screenMgr.m_languageSelect.Activate();
        return;
    }
    CScreen *s = &g_langScreen;
    s->Update();
    s->Release();
}
