// Widget CB3SatNavComponent (g_widgetMgr+0x70, size 0x9F0): the event / vehicle picker. It lists
// either career events (g_events) or the unlockable vehicles (g_vehicleIds), split by region
// (0 = US, 1 = EU, 2 = AS). Only the fields used by widgets_005/widgets_006 are named.
// Included by include/frontend/widgetmgr.h.
#ifndef FRONTEND_C_VT_003AB4D0_H
#define FRONTEND_C_VT_003AB4D0_H

#include "core/defs.h"                  // CgsID
#include "frontend/feheap.h"            // CFeWidget
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "core/vec2.h"
#include "core/vec4.h"
struct CFeSprite;

// The id of a career event; a group entry (a cup) stands for its first event.
inline CgsID EventFirstId(int event)
{
    CgsID id = g_events[event];
    if (id < kNumEventGroups)
        id = g_eventGroups[id][0];
    return id;
}

class CB3SatNavComponent : public CFeWidget
{
public:
    void Slot0(int arg);
    void Release();

    bool  NextEntry();                  // 0xE2480 (this on the stack, ret 4; p424_mix: no extra arg, forwards twin of PrevEntry)
    bool  PrevEntry();                  // 0xE21D0 (this on the stack, ret 4; p423_fe: seeks back to the nearest unlocked entry)
    int   IndexOfId(int id);            // 0xD84D0 (this EAX, id EDI): position of id in this region's list, -1 = none
    bool  Func_D8530(int kind, int sel, int b);   // 0xD8530 (this EBX, three stack args, ret 0xC; opens the picker for a page; added p446; p539: returns true, `mov al,1` before the ret)
    int   Func_D80E0(int region, int slot);   // 0xD80E0 (this, region and slot on the stack, ret 0xC; p384_fron: lists the entries of the region on the slot's course, returns the unlocked count)
    void  RefreshStatus();              // 0xD8400 (this on the stack, ret 4)
    bool  MovePrev();                   // 0xE1130 (this EAX)
    bool  MoveNext();                   // 0xE11F0 (this EAX)
    void  Rebuild();                    // 0xDD250 (this on the stack, ret 4; not decompiled yet)
    CgsID CurrentTrack();               // 0xE2780 (this EAX)
    CgsID SelectedId();                 // 0xE27E0 (this EAX)
    bool  IsSelectedLocked();           // 0xE2840 (this ECX)
    void  PlaceBar(float t);            // 0xDD630 (this EDX, t XMM3; p177_fe: positions the selection bar, blend t)
    void  Func_DDCF0();                 // 0xDDCF0 (this EAX; allocates the five backdrop sprites; p473_fe)
    void  Func_DE220(float t);         // 0xDE220 (this ESI, t XMM0; not decompiled; p209_fe)
    void  Func_E1AF0(float t);          // 0xE1AF0 (this EAX, t on the stack, ret 4; p244_fe: moves the two edge sprites to the blended layout point)
    void  Func_DA910(float t);          // 0xDA910 (this ESI, t on the stack, ret 4; p244_fe: not decompiled)
    void  Func_E1F10(float dt);         // 0xE1F10 (this EAX, dt on the stack, ret 4; p378_fron: per-state update)
    void  Func_E12D0(float t, bool flag);   // 0xE12D0 (this EAX, t and flag on the stack, ret 8; p378_fron: not decompiled)
    void  Func_DAED0();                 // 0xDAED0 (this on the stack, ret 4; p378_fron: not decompiled)
    void  Func_DD9C0();                 // 0xDD9C0 (this EAX; p378_fron: not decompiled)
    void  Func_DB4E0();                 // 0xDB4E0 (this on the stack, ret 4; p378_fron: not decompiled)
    void  Func_E0440(int arg);          // 0xE0440 (this ESI, arg on the stack, ret 4; not decompiled; p209_fe)
    void  Func_DD850(float dt);         // 0xDD850 (this ESI, dt on the stack, ret 4; p221_fe: moves the selection bar to the new entry, fades the flash colours)
    void  Init();                       // 0xD7F00 (this EAX; p258_fe)
    void  Func_E0080(float dt);
    void  Func_E0E80();                 // 0xE0E80 (this on the stack, ret 4; p374_fron: idle state, frees every heap block)
    void  Func_DA0B0();                 // 0xDA0B0 (this on the stack, ret 4; not decompiled; p374_fron)
    void  Func_E09F0();                 // 0xE09F0 (this on the stack, ret 4; not decompiled; p258_fe)
    void  Func_DF960();                 // 0xDF960 (this EAX; not decompiled; p258_fe)         // 0xE0080 (this ESI, dt XMM0; p258_fe)
    void  Func_E0250(float dt);         // 0xE0250 (this on the stack, dt XMM0, ret 4; p288_fron: reveal timer update, slides the two slots to the event's track point)
    void  Func_DF6E0();                 // 0xDF6E0 (this ECX; p370_fron: frees the sprite blocks, parks the picker at the layout point)
    void  Func_E0740();                 // 0xE0740 (this EBX; not decompiled; p288_fron)
    void  Func_DC3E0();                 // 0xDC3E0 (this EDI; not decompiled; p288_fron)
    void  Func_E0CA0();                 // 0xE0CA0 (this EAX; p288_fron: sets up the picker's scale/offset for the current layout box)
    void  Func_DAC70();                 // 0xDAC70 (this ESI; p366_fron: animates the entries' blink sprites, cues the sound)
    void  Func_E1CA0(float dt);         // 0xE1CA0 (this and dt on the stack, ret 8; p366_fron: tints the list panel, picks the list it draws)
    void  UpdateBars(float t);          // 0xDD740 (this EBX, t on the stack, ret 4; p177_fe: fades each entry's bar, then PlaceBar)

    // Fields past the named ones, reached by offset until the layout is split further.
    struct CFeSprite *&ArrowUp()    { return *(struct CFeSprite **)((char *)this + 0x220); }
    struct CFeSprite *&ArrowDown()  { return *(struct CFeSprite **)((char *)this + 0x224); }
    unsigned short &Count()         { return *(unsigned short *)((char *)this + 0x252); }
    struct CFeFlashSprite *&Spr(int i)  { return ((struct CFeFlashSprite **)((char *)this + 0x18C))[i]; }   // p366_fron
    struct CFeFlashSprite *&Flash()     { return *(struct CFeFlashSprite **)((char *)this + 0x1BC); }
    int  &SprParent()               { return *(int *)((char *)this + 0x228); }
    bool &Flag8E8()                 { return *(bool *)((char *)this + 0x8E8); }
    float &Clock()                  { return *(float *)((char *)this + 0x9B0); }
    int  &Status(int i)             { return ((int *)((char *)this + 0x2A4))[i]; }
    struct CFeSpriteSetup *&Bar()   { return *(struct CFeSpriteSetup **)((char *)this + 0x248); }   // p177_fe
    int  &Active()                  { return *(int *)((char *)this + 0x24C); }
    int  &Field700()                { return *(int *)((char *)this + 0x700); }
    char *EntryRaw(int i)           { return (char *)this + 0xA4 + i * 0x10; }   // 0x10-byte entries, first dword = a pointer to the entry's rect
    int  &Scroll()                  { return *(int *)((char *)this + 0x9B8); }
    int  &ScrollMax()               { return *(int *)((char *)this + 0x9BC); }
    int  &ScrollFocus()             { return *(int *)((char *)this + 0x9B4); }
    int  &ScrollTrail(int i)        { return ((int *)((char *)this + 0x9C0))[i]; }

    struct Entry                        // 0x10 bytes
    {
        int  index;                     // event or vehicle index, -1 = none
        char pad04[0xC];
    };

    char   m_0c[0xB0 - 0x0C];
    Entry  m_entries[26];               // +0x0B0
    unsigned short m_sel;               // +0x250
    char   m_252[2];
    int    m_region;                    // +0x254
    int    m_258;
    int    m_index;                     // +0x25C current event / vehicle
    int    m_260;
    int    m_id;                        // +0x264
    int    m_regionId[3];               // +0x268
    bool   m_regionIsVehicle[3];        // +0x274
    char   m_277;
    int    m_last;                      // +0x278
    int    m_pos;                       // +0x27C
    char   m_280[0x57C - 0x280];
    int    m_ids[3][0x1C];              // +0x57C per region
    char   m_6cc[0x710 - 0x6CC];
    float  m_710;                       // +0x710
    char   m_714[0x8E4 - 0x714];
    signed char m_8e4;                  // +0x8E4 state byte (0, 1, 2 blink, 3, 5, 6 parked); esc635: was bool, which made Func_E1CA0's `m_8e4 == 2` / `== 3` always false to the language (C4806; VC7.1 still emitted cmp al,2)
    bool   m_8e5;
    bool   m_isVehicle;                 // +0x8E6
    char   m_8e7[0x9F0 - 0x8E7];
};
// A slide slot of the picker (this+0x40 and this+0x80, 0x10 bytes each): two sprite pointers, the
// state word and the direction flag (p258_fe).
struct CPickSlot
{
    struct CFeSpriteDef *spr0;          // +0x00
    struct CFeSpriteDef *spr1;          // +0x04
    int   m_08;                         // +0x08
    bool  reverse;                      // +0x0C
};
// Sprite helpers of the same TU (0xD6600-0xE21D0). A flash sprite is the 0x40-byte sprite of
// the picker's highlight; its +0x20.. fields drive the blink.
struct CFeSprite;
struct CFeSpritePair { struct CFeSprite *a, *b; };
void FeSetPairAlpha(CFeSpritePair *pair, float alpha);            // 0xD6600 (pair EAX, alpha XMM0)

struct CFeFlashParams                   // +0x20, 0x18 bytes (copied as a unit)
{
    int   m_20;
    float m_24;                         // blink triangle waves (0xD7730)
    float m_28;
    float m_2c;
    float m_30;
    unsigned char m_34, m_35, m_36;     // bytes: 0xD7610's callers push 0x40 / 0x40 / 0xFF
    char  m_37;
};

struct CFeFlashSprite
{
    CVec2 pos;                          // +0x00
    CVec2 size;                         // +0x08
    CVec4 colour;                       // +0x10
    CFeFlashParams p;                   // +0x20
    char  m_38[4];
    void (*draw)(CFeFlashSprite *, void *);   // +0x3C
    void CopyFrom(const CFeFlashSprite *src);                     // 0xD76D0 (this EAX, src ECX)
    void Init(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
              float m30, int m20, unsigned char b34, unsigned char b35, signed char b36);  // 0xD7610 (ret 0x18; the callers push b36 as -1)
    void SetPhase(float unused, float t);                         // 0xD7730 (t XMM1)
};
float FeBlend(float t, int step);                                 // 0xDB480 (cdecl)
void  FeSetPulseRect(CFeFlashSprite *spr, const CVec2 *anchor, const CVec2 *size, float t);  // 0xD7E00 (EAX, ECX, EDX, XMM1)


// The lists of points the picker's panel draws (p366_fron): 0x419B90 has five dwords per vehicle, 0x41A360 two
// per event (9 / 12 / 7 per region).
struct SUiItem;
struct SPickList5
{
    short           x, y;       // +0x00 the entry's place on the map
    int             m_04, m_08;
    struct SUiItem *items;      // +0x0C
    int             count;      // +0x10

    CVec2 Position() const { return CVec2((float)x, (float)y); }    // the game expands it at every use, also inside comparisons (m49x, 0xDB4E0)
};
struct SPickList2 { struct SUiItem *items; int count; };
extern SPickList5 g_fe_419B90[];        // 0x00419B90
extern SPickList2 g_fe_41A360[];        // 0x0041A360
extern float g_fe_39F530[];             // 0x0039F530 per track (const data in the game)

typedef char CheckSize_C_vt_003AB4D0[sizeof(CB3SatNavComponent) == 0x9F0 ? 1 : -1];

#endif
