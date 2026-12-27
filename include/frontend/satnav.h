// CB3SatNavComponent (g_widgetMgr+0x70, size 0x9F0): the World Tour map of one region (0 = US, 1 = EU, 2 = AS), on
// which the player picks an event (g_events) or a vehicle (g_crashEventIds).
#ifndef FRONTEND_SATNAV_H
#define FRONTEND_SATNAV_H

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

// The map with its list of entries.
class CB3SatNavComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);
    void Release();

    bool  NextEntry();                  // 0xE2480 (this on the stack, ret 4): forwards twin of PrevEntry
    bool  PrevEntry();                  // 0xE21D0 (this on the stack, ret 4): seeks back to the nearest unlocked entry
    int   IndexOfId(int id);            // 0xD84D0 (this EAX, id EDI): position of id in this region's list, -1 = none
    bool  Prepare(int kind, int sel, int b);   // 0xD8530 (this EBX, three stack args, ret 0xC): opens the picker for a page; returns true
    int   CountEvents(int region, int slot);   // 0xD80E0 (this, region and slot on the stack, ret 0xC): lists the entries of the region on the slot's course, returns the unlocked count
    void  RefreshStatus();              // 0xD8400 (this on the stack, ret 4)
    bool  MovePrev();                   // 0xE1130 (this EAX)
    bool  MoveNext();                   // 0xE11F0 (this EAX)
    void  Rebuild();                    // 0xDD250 (this on the stack, ret 4)
    CgsID CurrentTrack();               // 0xE2780 (this EAX)
    CgsID SelectedId();                 // 0xE27E0 (this EAX)
    bool  IsSelectedLocked();           // 0xE2840 (this ECX)
    void  PlaceBar(float t);            // 0xDD630 (this EDX, t XMM3): positions the selection bar, blend t
    void  OpenIntro();                 // 0xDDCF0 (this EAX): allocates the five backdrop sprites
    void  UpdateIntro(float t);         // 0xDE220 (this ESI, t XMM0)
    void  MoveCursorLines(float t);          // 0xE1AF0 (this EAX, t on the stack, ret 4): moves the two edge sprites to the blended layout point
    void  UpdateTrackIconsAnim(float t);          // 0xDA910 (this ESI, t on the stack, ret 4)
    void  Update(float dt);         // 0xE1F10 (this EAX, dt on the stack, ret 4): per-state update
    void  UpdateZoom(float t, bool flag);   // 0xE12D0 (this EAX, t and flag on the stack, ret 8)
    void  OpenEntryView();                 // 0xDAED0 (this on the stack, ret 4)
    void  CloseEventList();                 // 0xDD9C0 (this EAX)
    void  UpdateEntryView();                 // 0xDB4E0 (this on the stack, ret 4)
    void  FadeOutSlots(int arg);          // 0xE0440 (this ESI, arg on the stack, ret 4)
    void  UpdateListCursor(float dt);         // 0xDD850 (this ESI, dt on the stack, ret 4): moves the selection bar to the new entry, fades the flash colours
    void  Init();                       // 0xD7F00 (this EAX)
    void  UpdateLocationSlots(float dt);         // 0xE0080 (this ESI, dt XMM0)
    void  LeaveLocation();                 // 0xE0E80 (this on the stack, ret 4): idle state, frees every heap block
    void  PrepareTrackIcons();                 // 0xDA0B0 (this on the stack, ret 4)
    void  FreeSlots();                 // 0xE09F0 (this on the stack, ret 4)
    void  BuildSlots();                 // 0xDF960 (this EAX)
    void  UpdateEventSlots(float dt);         // 0xE0250 (this on the stack, dt XMM0, ret 4): reveal timer update, slides the two slots to the event's track point
    void  EndIntro();                 // 0xDF6E0 (this ECX): frees the sprite blocks, parks the picker at the layout point
    void  BuildEventSlots();                 // 0xE0740 (this EBX)
    void  OpenEventList();                 // 0xDC3E0 (this EDI)
    void  OpenLocation();                 // 0xE0CA0 (this EAX): sets up the picker's scale/offset for the current layout box
    void  UpdateTrackIcons();                 // 0xDAC70 (this ESI): animates the entries' blink sprites, cues the sound
    void  UpdateTrackOutline(float dt);         // 0xE1CA0 (this and dt on the stack, ret 8): tints the list panel, picks the list it draws
    void  UpdateBars(float t);          // 0xDD740 (this EBX, t on the stack, ret 4): fades each entry's bar, then PlaceBar

    // Fields past the named ones, reached by offset.
    struct CFeSprite *&ArrowUp()    { return *(struct CFeSprite **)((char *)this + 0x220); }
    struct CFeSprite *&ArrowDown()  { return *(struct CFeSprite **)((char *)this + 0x224); }
    unsigned short &Count()         { return *(unsigned short *)((char *)this + 0x252); }
    struct CFeFlashSprite *&Spr(int i)  { return ((struct CFeFlashSprite **)((char *)this + 0x18C))[i]; }
    struct CFeFlashSprite *&Flash()     { return *(struct CFeFlashSprite **)((char *)this + 0x1BC); }
    int  &SprParent()               { return *(int *)((char *)this + 0x228); }
    bool &Flag8E8()                 { return *(bool *)((char *)this + 0x8E8); }
    float &Clock()                  { return *(float *)((char *)this + 0x9B0); }
    int  &Status(int i)             { return ((int *)((char *)this + 0x2A4))[i]; }
    struct CFeSpriteSetup *&Bar()   { return *(struct CFeSpriteSetup **)((char *)this + 0x248); }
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
    float  m_moveTime;                       // +0x710
    char   m_714[0x8E4 - 0x714];
    signed char m_viewState;                  // +0x8E4 state byte (0, 1, 2 blink, 3, 5, 6 parked)
    bool   m_shownEntry;
    bool   m_isCrashJunction;                 // +0x8E6
    char   m_8e7[0x9F0 - 0x8E7];
};
// A slide slot of the picker (this+0x40 and this+0x80, 0x10 bytes each): two sprite pointers, the
// state word and the direction flag.
struct CPickSlot
{
    struct CFeSpriteDef *spr0;          // +0x00
    struct CFeSpriteDef *spr1;          // +0x04
    int   m_08;                         // +0x08
    bool  reverse;                      // +0x0C
};
// Sprite helpers (0xD6600-0xE21D0). A flash sprite is the 0x40-byte sprite of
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


// The lists of points the picker's panel draws: 0x419B90 has five dwords per vehicle, 0x41A360 two
// per event (9 / 12 / 7 per region).
struct SUiItem;
struct SPickList5
{
    short           x, y;       // +0x00 the entry's place on the map
    int             moviePlace, movie;
    struct SUiItem *items;      // +0x0C
    int             count;      // +0x10

    CVec2 Position() const { return CVec2((float)x, (float)y); }    // must be called anew at every use (0xDB4E0)
};
struct SPickList2 { struct SUiItem *items; int count; };
extern SPickList5 g_crashEventPaths[];        // 0x00419B90
extern SPickList2 g_eventPaths[];        // 0x0041A360
extern float g_fe_39F530[];             // 0x0039F530 per track (const data in the game)

typedef char CheckSize_C_vt_003AB4D0[sizeof(CB3SatNavComponent) == 0x9F0 ? 1 : -1];

#endif
