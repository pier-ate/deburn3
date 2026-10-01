// Harness driver for src/track/track_006.cpp: call sites shaped like the originals.
#include "hud/hudwidget.h"

CTexDict *g_hudTextures;                // 0x004D1FE0

// The CRT's _stricmp (0x244C51) is outside LTCG: a naked cdecl stand-in, so LTCG cannot see
// which registers it leaves alone (copied from harness/hud/hud_standins.h).
extern "C" __declspec(naked) int __cdecl _stricmp(const char *a, const char *b)
{
    __asm
    {
        mov     ecx, [esp + 4]
        mov     edx, [esp + 8]
    again:
        mov     al, [ecx]
        cmp     al, [edx]
        jne     done
        inc     ecx
        inc     edx
        test    al, al
        jne     again
    done:
        movsx   eax, al
        ret
    }
}

struct CUser { char pad[0x20]; CTexture *tex; int a, b, c; };

extern "C" __declspec(dllexport) void HarnessEntry(CUser *u, const char *n)
{
    // 0x2decd: mov esi,[0x4d1fe0]; push "EATrax"; call; mov [edi+0x20],eax
    u->tex = g_hudTextures->Find("EATrax");
    u->a = 0; u->b = 0; u->c = 0;
    u[1].tex = g_hudTextures->Find(n);
}
