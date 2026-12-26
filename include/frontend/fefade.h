// The front end's shared object g_feFade (0x557880, 0x1A00 bytes): the menu colours, the 2D library's sprite pool, the widget list, the
// running screen with its fade, and the per-frame text pool. p8x: one object; its 31 parts were globals of their own
// (g_feScreen* / g_feColour* / g_feFlag_* and the sprite dictionary). gamemodes/modec.h had a second view of the class.
#ifndef FRONTEND_FEFADE_H
#define FRONTEND_FEFADE_H

#include "core/vec4.h"
#include "cg1/unicode.h"                // UTF16

struct CFeBlock
{
    CFeBlock *next;
    CFeBlock *prev;
};

struct CFeHeap
{
    char      m_pad00[0x10];
    CFeBlock *freeList;                 // +0x10
};

struct CFeBlockList
{
    CFeHeap  *heap;                     // +0x00 owner of the free list
    CFeBlock *used;                     // +0x04 blocks in use
};

struct CFeHeapLayer                     // 0x10 bytes
{
    int          mode;                  // +0x00
    CFeBlockList blocks;                // +0x04
    int          m_0C;
};

// The 2D library's sprite-pool object at 0x557A20 (render2d_006). Its +0x2C is the heap layer
// table. Free (0x1C68C0, mem=EAX, layer=ECX, this on the stack, ret 4) is FeFree: defined
// `inline` in its own file, so LTCG inlines it into the widgets (0xEE490 has 7 copies) while
// 0xE2B50 calls it out of line.
struct CFeTexDict
{
    // 0x1C6850: takes a free sprite node from a layer's heap and returns its payload (node+8);
    // `parent` (in practice m_textureId) is stored at +0x38 of the node (this=ECX, layer=EAX,
    // parent on the stack, ret 4). Was also declared as `int Find(int id)` (feheap.h),
    // `FeAllocSprite` (fesprite.h) and hud's CHudView::AllocSprite.
    // match_m24/m26: the original declares it (parent, layer). Arguments are evaluated right to left, so its
    // callers compute the layer before they load and push the parent; with (layer, parent) the parent's
    // load+push came first and took EAX (0xEDC70, 0xEDAF0, 0x96120, 0xED090 MATCH). Call it directly: an
    // inline (layer, parent) forwarder is not equivalent (it moved ShowCentre 0xB84C0's `parent` to the stack).
    struct CFeSpriteDef *Alloc(int parent, int layer);
    void Free(int layer, void *mem);    // 0x1C68C0

    // The same body inlined: the game inlines FeFree into loops (e.g. 0xD3860) and calls
    // 0x1C68C0 out of line from straight-line code in the same TU, which one definition marked
    // `inline` can't reproduce (LTCG inlines every site), so the loops use this copy (W4D).
    // esc678: __forceinline; as a plain in-class inline the whole-program link called an out-of-line copy
    // five times from 0xD1440 (a harness MATCH).
    __forceinline void FreeInline(void *mem, int layer)
    {
        CFeBlock *block = (CFeBlock *)mem - 1;
        CFeBlockList *list = &m_layers[layer].blocks;
        if (block->next)
            block->next->prev = block->prev;
        if (block->prev) {
            block->prev->next = block->next;
            block->prev = 0;
        } else {
            // matching (i4w): VC folds the null test away, but it sets the ECX / EDX order of the push below
            list->used = block->next ? block->next : 0;
        }
        block->next = list->heap->freeList;
        if (block->next)
            block->next->prev = block;
        list->heap->freeList = block;
    }

    char          m_pad00[0x14];
    // +0x14 (0x557A34): the frontend's texture id, the `parent` every widget passes to Alloc. esc70: the
    // game reads it as a member of this address-taken object, so LTCG keeps its loads in order with
    // stores through pointers and reloads it after calls. A standalone `g_feTextureId` let LTCG move the
    // load (Show 0xC6690); esc71 converted every use to this member and removed the global.
    int           m_textureId;
    char          m_pad18[0x14];
    CFeHeapLayer *m_layers;             // +0x2C (0x557A4C)
};

// Transient strings handed to widgets; CFeFade::Reset clears them. The methods are in frontend/flow/flow_001.cpp (frontend/fetext.h).
class CFeStringPool
{
public:
    UTF16 *AddTime(float seconds);      // 0x64180 (this=EDI, seconds=XMM0)

    UTF16  m_buf[0xC00];
    UTF16 *m_next;                      // +0x1800 bump allocator for screen texts
};

class CFeWidget;

struct CFeFade
{
    CVec4 colour;                       // +0x000 the normal item colour
    CVec4 m_selected;                   // +0x010 the selected item
    CVec4 m_highlight;                  // +0x020
    CVec4 m_colour30;                   // +0x030
    CVec4 m_text;                       // +0x040
    CVec4 m_text2;                      // +0x050
    CVec4 m_colour60[6];                // +0x060
    CVec4 m_fade1;                      // +0x0C0
    CVec4 m_fade2;                      // +0x0D0
    CVec4 m_fade3;                      // +0x0E0
    CVec4 m_colourF0;                   // +0x0F0
    CVec4 m_black;                      // +0x100 lists
    CVec4 m_white;                      // +0x110
    CVec4 m_panelA;                     // +0x120
    CVec4 m_panelB;                     // +0x130
    CVec4 m_colour140;                  // +0x140
    CVec4 m_panelWide;                  // +0x150
    CVec4 m_colour160[2];               // +0x160
    CVec4 m_caption;                    // +0x180
    CVec4 m_caption2;                   // +0x190
    CFeTexDict     m_texDict;           // +0x1A0 the sprite view
    void          *m_viewCamera;        // +0x1D0 passed to CSpriteView::Render (0x557A50; meaning not proven)
    int            m_nextLayer;         // +0x1D4 next free layer number (bumped by 5)
    CFeWidget     *m_widgets;           // +0x1D8 list of registered widgets
    float          m_timer;             // +0x1DC of the running phase
    float          m_progress;          // +0x1E0 screen transition progress, 0..1
    int            m_phase;             // +0x1E4 0..6 (3 = forward fade, 4 = back fade, 6 = none)
    int            m_result;            // +0x1E8 what the fade leads to (FeStartScreenForward / Back)
    int            m_pad;               // +0x1EC the pad that started it (g_game.input.m_b38)
    void          *m_screen;            // +0x1F0 the current screen
    int            m_1f4;               // +0x1F4
    CFeStringPool  m_strings;           // +0x1F8
    bool           m_carSlotsWait;      // +0x19FC set while the car slots wait to be applied
    bool           m_19fd;              // +0x19FD
    bool           m_19fe;              // +0x19FE
    bool           m_startFlag;         // +0x19FF the `flag` of FeStartScreenForward / Back

    void Reset();                       // 0x63670 (this=EAX)
    void Func_63050();                  // 0x63050 (this=ESI): start-up
    void Func_636D0();                  // 0x636D0 (this=ESI; R1: called by CB3Game::BeginTask): per-frame update
    bool Func_63590();                  // 0x63590 (this=ESI): resets the sprite view, HUD slot textures and the request block
    bool CloseScreen();                 // 0x27D20 (this=EAX): resets the front end if a screen is up
};
typedef char CFeFade_size_check[sizeof(CFeFade) == 0x1A00 ? 1 : -1];

extern CFeFade g_feFade;                // 0x00557880

#endif
