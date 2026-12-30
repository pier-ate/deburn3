// Harness driver for src/frontend/widgets/trackselector.cpp.
#define FE_W3B_SET
#define FE_INLINE_FEFREE
#include "frontend/widgets/widget_standins.h"
#include "frontend/fesprite.h"
#include "assets/idlist.h"
#include "assets/progressiondata.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "track/texdict.h"

// FeFree inlined, as in the game's Release (w3b_feheap.h form).
__forceinline void CFeSpritePool::Free(int layer, void *mem)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &m_layers[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}
typedef void (CFeSpritePool::*PFN_FeFree)(int, void *);
PFN_FeFree volatile g_keepFeFree = &CFeSpritePool::Free;

void CB3HSelectComponent::UpdateFrame(int arg) {}
CB3HSelectComponent g_w568;

CVec2 g_carArrowLeftUV1;  // g_carArrowLeftUV0: defined in src/frontend/widgets/trackselector.cpp (tools/datadefs.py)  // g_carArrowRightUV0: defined in src/frontend/widgets/trackselector.cpp (tools/datadefs.py)  // g_carArrowRightUV1: defined in src/frontend/widgets/trackselector.cpp (tools/datadefs.py)  // g_carArrowSize: defined in src/frontend/widgets/trackselector.cpp (tools/datadefs.py)
CB3Game g_game;
const CgsID g_crashEventIds[kNumCrashEventIds] = { 1 };
const CgsID g_trackVariants[kNumTrackVariants] = { 2 };
const int g_trackVariantNameIds[kNumTrackVariants] = { 3 };

// 0x158640 FindTrackIndex: inlined across files in the game (declared inline in the original).
inline int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < kNumTrackVariants; i++) {
        if (g_trackVariants[i] == id)
            return i;
    }
    return -1;
}
int (*volatile g_keepFind)(CgsID) = &FindTrackIndex;

// 0x157630 CIdList::GetRegion: inlined across files too (assets_007's body).
inline int CIdList::GetRegion(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    switch (name[0]) {
    case 'A':
        return REGION_AS;
    case 'E':
        return REGION_EU;
    case 'U':
        return REGION_US;
    }
    return REGION_NONE;
}
typedef int (CIdList::*PFN_GetRegion)(CgsID);
PFN_GetRegion volatile g_keepGetRegion = &CIdList::GetRegion;

// 0x157940 IsInRegion: entry=EAX, region on the stack, char result; calls out.
char IsInRegion(int entry, int region)
{
    CONV_STACK(region);
    g_feSink[13] = entry;
    g_feClob();
    return (char)(g_feSink[14] == region);
}

// 0x2DDF0 CTexDict::Find (this=ESI, name on the stack, ret 4): the HUD stand-in body.
extern "C" int __cdecl _stricmp(const char *a, const char *b);
CGtTexture *CTexDict::Find(const char *name)
{
    for (int i = 0; i < count; i++) {
        CGtTexture *t = entries[i].tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}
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
        // esc496: the CRT's _stricmp is outside LTCG, so its callers keep no XMM value across it (esc494)
        xorps   xmm0, xmm0
        xorps   xmm1, xmm1
        xorps   xmm2, xmm2
        xorps   xmm3, xmm3
        xorps   xmm4, xmm4
        xorps   xmm5, xmm5
        xorps   xmm6, xmm6
        xorps   xmm7, xmm7
        ret
    }
}

void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[7] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

// 0xF68E0 CFeSprite::SetText: this and 7 more on the stack (ret 0x20), text=EAX, pivot=ECX.
// esc690: the real body, from trackselector.settext.cpp (src/frontend/render/textsprites.cpp). The stand-in
// that was here (three field stores + an opaque call) left Refresh 0xCB040 at 9.

static __declspec(noinline) int CallRefresh()
{
    return (int)g_w568.Refresh();           // 0x80AC1 (this=EBX)
}

extern "C" __declspec(dllexport) int HarnessEntry(int mode, int region, int index)
{
    g_w568.Init(mode, region, index);       // 0x807A2: mode=EAX, region=ECX, this=EDX
    g_w568.Next();                          // 0x80AF4
    int id = CallRefresh();
    CFeWidget *w = &g_w568;
    w->Release();
    return id;
}
