// CB3SatNavComponent (g_widgetMgr+0x70, size 0x9F0): the World Tour map of one region (0 = US, 1 = EU, 2 = AS), on
// which the player chooses a location and there a race event (g_events) or a crash junction (g_crashEventIds).
#ifndef FRONTEND_SATNAV_H
#define FRONTEND_SATNAV_H

#include "core/defs.h"                  // CgsID
#include "frontend/feheap.h"            // CFeWidget
#include "assets/events.h"
#include "assets/progressiondata.h"
#include "core/vec2.h"
#include "core/vec4.h"
#include "cg1/uilist.h"                 // SUiItemList
struct CGt2dFrame;
struct CFeSprite;
struct CFeSpriteDef;
struct CFeSpriteSetup;
struct CFeFlashSprite;

// The id of a career event; a group entry (a cup) stands for its first event.
inline CgsID EventFirstId(int event)
{
    CgsID id = g_events[event];
    if (id < kNumEventGroups)
        id = g_eventGroups[id][0];
    return id;
}

// Two lines that cross on the map: a upright, b level. The first pair is the cursor.
struct CFeSpritePair { struct CFeSprite *a, *b; };

// The two slide-out panels beside a location or an event. The direction is 0 or 1, -1 = by the side of the screen.
struct CPickSlot                        // the name
{
    struct CFeSpriteDef *panel;         // +0x00
    struct CFeSpriteDef *name;          // +0x04
    struct CFeSpriteDef *line;          // +0x08 the second line
    signed char opensLeft;              // +0x0C 1 = to the left of its point, -1 = by the side of the screen
};
struct CPickCountSlot                   // "won / unlocked", or the car to win
{
    struct CFeSpriteDef *icon;          // +0x00
    struct CFeSpriteDef *panel;         // +0x04
    struct CFeSpriteDef *won;           // +0x08
    struct CFeSpriteDef *unlocked;      // +0x0C
    unsigned short wonText[4];          // +0x10
    unsigned short unlockedText[4];     // +0x18
    char  pad20[2];
    signed char opensLeft;              // +0x22
};

// The map with its list of entries.
class CB3SatNavComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);
    void Release();

    bool  NextEntry();                  // 0xE2480 (this on the stack, ret 4): on to the next location with something unlocked
    bool  PrevEntry();                  // 0xE21D0 (this on the stack, ret 4): the same backwards
    int   IndexOfId(int id);            // 0xD84D0 (this EAX, id EDI): position of id in this region's list, -1 = none
    enum EOpenKind { OPEN_MAP = 0, OPEN_EVENT_LIST = 1 };       // Prepare's kind
    enum EStart                         // Prepare's start
    {
        START_NEW           = 0,        // on the location with a new event
        START_ZOOMED        = 1,        // the same with the zoom at its end; nobody passes it
        START_KEEP_LOCATION = 2         // on the location that was open before
    };
    bool  Prepare(int kind, int region, int start);  // 0xD8530 (this EBX, three stack args, ret 0xC): opens the map of a region; returns true
    int   CountEvents(int region, int slot);   // 0xD80E0 (this, region and slot on the stack, ret 0xC): lists the entries of the region on the slot's course, returns the unlocked count
    void  RefreshStatus();              // 0xD8400 (this on the stack, ret 4)
    bool  MovePrev();                   // 0xE1130 (this EAX)
    bool  MoveNext();                   // 0xE11F0 (this EAX)
    void  Rebuild();                    // 0xDD250 (this on the stack, ret 4)
    CgsID CurrentTrack();               // 0xE2780 (this EAX)
    CgsID SelectedId();                 // 0xE27E0 (this EAX)
    bool  IsSelectedLocked();           // 0xE2840 (this ECX)
    void  PlaceBar(float t);            // 0xDD630 (this EDX, t XMM3): positions the selection bar, blend t
    void  OpenIntro();                 // 0xDDCF0 (this EAX): makes the intro's four pictures and the quad that ends the 3D view
    void  UpdateIntro(float t);         // 0xDE220 (this ESI, t XMM0)
    void  MoveCursorLines(float t);          // 0xE1AF0 (this EAX, t on the stack, ret 4): moves the cursor's two lines towards the selected location
    void  UpdateTrackIconsAnim(float t);          // 0xDA910 (this ESI, t on the stack, ret 4)
    void  Update(float dt);         // 0xE1F10 (this EAX, dt on the stack, ret 4): per-state update
    void  UpdateZoom(float t, bool flag);   // 0xE12D0 (this EAX, t and flag on the stack, ret 8)
    void  OpenEntryView();                 // 0xDAED0 (this on the stack, ret 4)
    void  CloseEventList();                 // 0xDD9C0 (this EAX)
    void  UpdateEntryView();                 // 0xDB4E0 (this on the stack, ret 4)
    void  FadeOutSlots(int arg);          // 0xE0440 (this ESI, arg on the stack, ret 4)
    void  UpdateListCursor(float dt);         // 0xDD850 (this ESI, dt on the stack, ret 4): moves the selection bar to the new entry, uncovers its name
    void  Init();                       // 0xD7F00 (this EAX)
    void  UpdateLocationSlots(float dt);         // 0xE0080 (this ESI, dt XMM0)
    void  LeaveLocation();                 // 0xE0E80 (this on the stack, ret 4): starts the zoom back to the map, frees the panels and markers
    void  PrepareTrackIcons();                 // 0xDA0B0 (this on the stack, ret 4)
    void  FreeSlots();                 // 0xE09F0 (this on the stack, ret 4)
    void  BuildSlots();                 // 0xDF960 (this EAX)
    void  UpdateEventSlots(float dt);         // 0xE0250 (this on the stack, dt XMM0, ret 4): slides out the two panels at the event's track
    void  EndIntro();                 // 0xDF6E0 (this ECX): frees the intro's sprites, puts the cursor on the current location
    void  BuildEventSlots();                 // 0xE0740 (this EBX)
    void  OpenEventList();                 // 0xDC3E0 (this EDI)
    void  OpenLocation();                 // 0xE0CA0 (this EAX): starts the zoom into the current location and opens its list
    void  UpdateTrackIcons();                 // 0xDAC70 (this ESI): animates the entries' blink sprites, cues the sound
    void  UpdateTrackOutline(float alpha);      // 0xE1CA0 (this and alpha on the stack, ret 8): tints the location's outline and picks its path
    void  UpdateBars(float t);          // 0xDD740 (this EBX, t on the stack, ret 4): slides the rows of the list in, then PlaceBar

    // A row of the list of a location's events or junctions.
    struct Entry
    {
        struct CFeSpriteDef *label;     // +0x00
        struct CFeSpriteDef *icon;      // +0x04
        struct CFeSpriteDef *badge;     // +0x08
        int  index;                     // +0x0C number of the event or junction, -1 = none
    };

    enum EView                          // m_viewState. Nothing sets 4
    {
        VIEW_INTRO       = 0,           // the flight down to the region
        VIEW_CURSOR_MOVE = 1,           // the cursor's lines move to another location
        VIEW_MAP         = 2,           // the player chooses a location
        VIEW_EVENT_LIST  = 3,           // the player chooses an event of the location
        VIEW_ZOOM_IN     = 5,           // from the map to the list
        VIEW_ZOOM_OUT    = 6            // and back
    };

    enum EIntroPhase                    // m_introPhase, the flight down to the region. The three _HOLD phases are always jumped over
    {
        INTRO_FADE_IN     = 0,          // the first picture (m_introFront[0]) fades in and is zoomed into
        INTRO_ZOOM_1      = 1,
        INTRO_HOLD_1      = 2,
        INTRO_ZOOM_1_LAST = 3,
        INTRO_FADE_TO_2   = 4,          // the second picture fades in over it, both are zoomed into
        INTRO_ZOOM_2      = 5,
        INTRO_HOLD_2      = 6,
        INTRO_SLOW_DOWN   = 7,          // the zoom into the second picture comes to rest
        INTRO_HOLD_BACK   = 8,
        INTRO_FADE_BACK   = 9,          // the pictures behind (m_introBack), the second fades in over the first
        INTRO_FADE_MAP    = 10,         // the six tiles of the map fade in
        INTRO_CURSOR      = 11,         // the lines of the cursor come in
        INTRO_END         = 12
    };

    char   m_pad0C[4];
    CVec2  m_mapScale;                 // +0x010 scale of the whole map
    CVec2  m_zoomScale;                 // +0x018 scale and
    CVec2  m_zoomOffset;                // +0x020 offset of the map with the location's box filling the view
    CVec2  m_cursor;                    // +0x028 where the cursor's lines cross
    CFeSpritePair m_cursorLines[2];     // +0x030 the second only while a location's box is framed (UpdateZoom)
    CPickSlot  m_nameSlots[4];          // +0x040 only the first is used
    CPickCountSlot m_countSlot;         // +0x080
    Entry  m_entries[12];               // +0x0A4
    struct CFeSprite *m_mapTiles[6];    // +0x164 two rows of three
    struct CFeSpriteDef *m_barShade;    // +0x17C shade above
    struct CFeSpriteDef *m_titleBar;    // +0x180 the bar at the bottom
    char   m_pad184[4];
    struct CFeSpriteDef *m_grid;        // +0x188
    struct CFeFlashSprite *m_icons[12]; // +0x18C one per location
    struct CFeFlashSprite *m_flash;     // +0x1BC copy of the selected location's icon
    struct CFeSpriteDef *m_newLabels[12];   // +0x1C0 "NEW" beside an icon
    struct CFeFlashSprite *m_trackSprites[5];   // +0x1F0 at m_trackPoints
    struct CFeSprite *m_introFront[2];  // +0x204
    struct CFeSprite *m_introBack[2];   // +0x20C
    struct CFeSpriteDef *m_box;         // +0x214 the location's box
    struct CFeSprite *m_introQuad;      // +0x218 ends the 3D view
    int    m_introPhase;                // +0x21C
    struct CFeSprite *m_upArrow;        // +0x220
    struct CFeSprite *m_downArrow;      // +0x224
    CGt2dFrame *m_root;                 // +0x228 node of the map
    struct SUiPanel *m_outline;         // +0x22C the track's outline
    struct CFeSpriteDef *m_edgeShade;   // +0x230
    struct CFeSpriteDef *m_edgeLine;    // +0x234
    struct CFeSpriteDef *m_listImage;   // +0x238
    struct CFeSpriteDef *m_listGrid;    // +0x23C
    struct CFeSpriteDef *m_titlePanel;  // +0x240
    struct CFeSpriteDef *m_titleText;   // +0x244
    struct CFeSpriteSetup *m_selectBar; // +0x248
    CGt2dFrame *m_listNode;             // +0x24C node of the list, null = closed
    unsigned short m_sel;               // +0x250
    unsigned short m_count;             // +0x252 entries in the list
    int    m_region;                    // +0x254
    int    m_pad258;
    int    m_index;                     // +0x25C current event / junction
    int    m_260;                       // +0x260 written, never read
    int    m_id;                        // +0x264
    int    m_regionId[3];               // +0x268
    bool   m_regionIsCrashJunction[3];        // +0x274
    char   m_pad277;
    int    m_last;                      // +0x278
    int    m_pos;                       // +0x27C
    char   m_pad280[0x28C - 0x280];
    float  m_blinkTime;                 // +0x28C
    bool   m_outlineChanged;            // +0x290
    char   m_pad291[3];
    SUiItemList m_outlineList;          // +0x294
    int    m_status[13];                // +0x2A4 per location
    CVec2  m_trackPoints[5];            // +0x2D8 a CTrackMapMarks
    int    m_shownEvent;                // +0x300 -1 = none
    int    m_locationEntries[12][12];   // +0x304 per location
    int    m_kindCounts[14];            // +0x544 events listed, per kind
    int    m_ids[3][0x1C];              // +0x57C per region
    enum { NO_ENTRY_TEXT = 0 };         // the row of the list has no entry, it stays empty
    int    m_entryTexts[12];            // +0x6CC text ids, or NO_ENTRY_TEXT
    char   m_6fc;                       // +0x6FC only cleared
    char   m_pad6FD[3];
    int    m_nextEvent;                 // +0x700 where the search for the next entry goes on
    float  m_stateTime;                 // +0x704
    float  m_slotTime;                  // +0x708
    float  m_textTime;                  // +0x70C since the entry was selected
    float  m_moveTime;                  // +0x710
    float  m_714;                       // only cleared
    int    m_718;                       // only cleared
    int    m_numUnlocked[28];           // +0x71C per location
    int    m_numEntries[28];            // +0x78C
    int    m_numGold[28];               // +0x7FC
    int    m_numWithCar[28];            // +0x86C with a car still to win (a crash junction counts also after gold)
    int    m_numJunctions;              // +0x8DC
    int    m_numLocations;              // +0x8E0
    signed char m_viewState;            // +0x8E4 VIEW_INTRO ..
    signed char m_shownEntry;           // +0x8E5 -1 = none
    bool   m_isCrashJunction;                 // +0x8E6
    bool   m_listBuilt;                 // +0x8E7
    bool   m_fadeIcons;                 // +0x8E8
    bool   m_showCount;                 // +0x8E9 m_countText is shown, not m_slotText
    const unsigned short *m_slotText;   // +0x8EC
    unsigned short m_newText[0x20];     // +0x8F0
    unsigned short m_countText[0x40];   // +0x930
    float  m_clock;                     // +0x9B0
    int    m_nextJunction;              // +0x9B4 where the search for the next junction goes on
    int    m_junctionPos;                    // +0x9B8 place of the selected junction in m_listedJunctions (not of the first row shown)
    int    m_junctionCount;                 // +0x9BC how many junctions are listed
    int    m_listedJunctions[12];           // +0x9C0 the junctions listed, also those out of sight
};
// Sprite helpers (0xD6600-0xE21D0). A flash sprite is the 0x40-byte sprite of
// an icon on the map; its +0x20.. fields drive the blink.
void FeSetPairAlpha(CFeSpritePair *pair, float alpha);            // 0xD6600 (pair EAX, alpha XMM0)

enum { FLASH_NO_OUTLINE = 0x8F, FLASH_NO_NUMBER = 0xFF };   // CFeFlashParams::m_outlineIcon, m_number

struct CFeFlashParams                   // +0x20, 0x18 bytes (copied as a unit)
{
    int   m_id;
    float m_pulse;                         // blink triangle waves (0xD7730); < 0: no growth
    float m_outlinePhase;                  // the outline grows and fades with it
    float m_scale;
    float m_angle;                         // degrees
    // Icon and outline are indices of g_feIconTextures (outline 0x8F = none), the number is printed on the icon (0xFF = none).
    unsigned char m_icon, m_outlineIcon, m_number;     // bytes: 0xD7610's callers push 0x40 / 0x40 / 0xFF
    char  m_pad37;
};

// The blinking sign of a location, an event or a junction on the map: icon, outline and number in one sprite.
struct CFeFlashSprite
{
    CVec2 pos;                          // +0x00
    CVec2 size;                         // +0x08
    CVec4 colour;                       // +0x10
    CFeFlashParams p;                   // +0x20
    char  m_pad38[4];
    void (*draw)(CFeFlashSprite *, void *);   // +0x3C
    void CopyFrom(const CFeFlashSprite *src);                     // 0xD76D0 (this EAX, src ECX)
    void Init(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
              float angle, int id, unsigned char icon, unsigned char outlineIcon, signed char number);  // 0xD7610 (ret 0x18; the callers push number as -1)
    void SetPhase(float unused, float t);                         // 0xD7730 (t XMM1)
};
float FeBlend(float t, int step);                                 // 0xDB480 (cdecl)
void  FeSetPulseRect(CFeFlashSprite *spr, const CVec2 *anchor, const CVec2 *size, float t);  // 0xD7E00 (EAX, ECX, EDX, XMM1)


struct SUiItem;
// A crash junction on the map: its place, its film and the path (Bezier segments) that is drawn for it.
struct SCrashEventPath
{
    short           x, y;       // +0x00 the entry's place on the map
    int             moviePlace, movie;
    struct SUiItem *items;      // +0x0C
    int             count;      // +0x10

    CVec2 Position() const { return CVec2((float)x, (float)y); }    // must be called anew at every use (0xDB4E0)
};
// The line that is drawn on the map for a location (assets/uipaths.h).
struct SLocationPath { struct SUiItem *items; int count; };
extern SCrashEventPath g_crashEventPaths[];        // 0x00419B90
extern SLocationPath g_locationPaths[];        // 0x0041A360
extern float g_trackOutlineSides[];             // 0x0039F530 per track (const data in the game)

typedef char CheckSize_CB3SatNavComponent[sizeof(CB3SatNavComponent) == 0x9F0 ? 1 : -1];

#endif
