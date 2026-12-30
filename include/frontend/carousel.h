// CB3CarouselComponent (g_widgetMgr+0x61C0, size 0x268): an upright list of pictures, of cars or of rewards, that slides when
// the player picks another one.
#ifndef FRONTEND_CAROUSEL_H
#define FRONTEND_CAROUSEL_H

#include "frontend/feheap.h"
#include "core/vec2.h"

class CGtTexture;

class CB3CarouselComponent : public CFeWidget
{
public:
    enum ELayout                        // m_layout
    {
        LAYOUT_CARS      = 0,
        LAYOUT_PICTURES  = 1            // the narrower list of the other kinds
    };
    enum EState                         // m_state: how the list slides
    {
        STATE_IDLE         = 0,
        STATE_STEP_BACK    = 1,         // to the entry above
        STATE_STEP_FORWARD = 2,         // to the entry below
        STATE_PAGE_FORWARD = 3,         // to the next class
        STATE_PAGE_BACK    = 4          // to the class before
    };

    void UpdateFrame(int arg);                // 0xBD9A0
    void Release();                     // 0xBDA90
    void Update(int dt);                // 0xBD850 (this=EAX, dt on the stack, ret 4)
    // 0xBD5E0 (this=ESI=&g_carousel, cls=EAX, six stack args, ret 0x18): selects a car/page, clamping to an available vehicle, then sets up the list via Prepare
    void PrepareCarSelect(int cls, int mode, int onlyCar, int n, bool heavyweights, bool special, int colour);
    bool Prepare(int entry, int layout, int kind, bool panel);   // 0xBD180 (this=EBX, entry=EAX, three stack args, ret 0xC)

    bool CanStepForward();              // 0xBDED0 (this=EAX)
    bool CanStepBack();                 // 0xBDEF0 (this=EAX)
    bool CanPageBack();                 // 0xBDF60 (this=EAX)
    void BeginStepBack();               // 0xBE030 (this=EAX)
    void BeginPageForward();            // 0xBE070 (this=EAX)
    void BeginPageBack();               // 0xBE0D0 (this=EAX)
    void FreeRowSprites();                  // 0xBD9C0 (this=EBX)
    void ShowCarName();                  // 0xBD0D0 (this=ESI)
    void BeginStepForward();            // 0xBDFF0 (this=EAX): the forward counterpart of BeginStepBack
    bool CanPageForward();              // 0xBDF10 (this=EAX)
    unsigned char IsUnlocked(int index); // 0xBEAE0 (this=EAX, index=EDX)
    void UpdateArrowColours();                  // 0xBD730 (this=EDX): dims the unusable arrow sprites
    CVec2 GetEntryPosition(int index);        // 0xBDD90 (this=ECX, hidden result pointer=EAX, index=EDX): position of list row `index`
    void Init();                        // 0xBCB10 (this=EAX)

    // The colours of the cars. All this=ECX.
    int  SlotColour(int slot);          // 0xBEB10 (slot=EAX; carstatbars.cpp): the colour of an entry's car, 0 while the class changes
    unsigned __int64 SlotCar(int slot); // 0xBEA70 (slot=EAX): the car id of an entry (0 when out of range)
    void NextColour();                  // 0xBE140: gives the selected car the next of its colours (at most 6)
    void SetColour(int colour);         // 0xBE1B0 (ret 4): sets the colour of the selected car

    struct Entry                        // 12 bytes
    {
        CGtTexture     *tex;              // +0x00 the picture; a car's has one surface per colour of the car
        signed char   idx;              // +0x04 number in the class, -1 for the other kinds
        signed char   cls;              // +0x05 the class, VCLASS_NONE for the other kinds
        unsigned char drawUnlocked;     // +0x06
        unsigned char unlocked;         // +0x07
        signed char   colour;           // +0x08 the chosen colour
        char          pad09[3];
    };
    Entry m_entriesA[20];               // +0x0C
    Entry m_entriesB[20];               // +0xFC the new class while the class changes
    struct CFeSpriteDef *m_pictures[4]; // +0x1EC the visible rows
    struct CFeSpriteDef *m_locks[4];    // +0x1FC the "?" of a locked car
    struct CFeSpriteDef *m_panel;       // +0x20C
    struct CFeSpriteDef *m_bar;         // +0x210 behind the selected row
    struct CFeSpriteDef *m_node;        // +0x214 the node the rows hang on
    struct CFeSprite *m_className;      // +0x218
    struct CFeSprite *m_carName;        // +0x21C
    struct CFeSprite *m_upArrow;        // +0x220
    struct CFeSprite *m_downArrow;      // +0x224
    struct CFeSprite *m_leftArrow;      // +0x228 beside the name of the class
    struct CFeSprite *m_rightArrow;     // +0x22C
    int   m_layout;                     // +0x230 LAYOUT_
    int   m_kind;                       // +0x234 what is listed: FEICONKIND_ (feicons.h). Cars use m_entriesB while the class changes
    int   m_state;                      // +0x238 STATE_
    float m_stateTime;                  // +0x23C
    int   m_prevPos;                    // +0x240
    int   m_pos;                        // +0x244
    int   m_count;                      // +0x248
    int   m_countB;                     // +0x24C entries in m_entriesB
    int   m_colour;                     // +0x250 the colour to begin with
    int   m_prevPage;                   // +0x254 the class before the change
    int   m_page;                       // +0x258
    int   m_mode;                       // +0x25C the only class, or VCLASS_NONE: the player can change it
    int   m_onlyCar;                    // +0x260 the one car to show, -1 = all
    bool  m_heavyweights;               // +0x264 class 6 can be chosen
    bool  m_special;                    // +0x265 class 5, and the tenth car of each class, can be chosen
    char  m_pad266[0x268 - 0x266];
};
typedef char CheckSize_CB3CarouselComponent[sizeof(CB3CarouselComponent) == 0x268 ? 1 : -1];


#include "cg1/cgsid.h"
void __stdcall FillCarouselEntries(CB3CarouselComponent *w);        // 0xBE250 (ret 4)
void __stdcall LayoutClassName(CB3CarouselComponent *w);        // 0xBCF50 (ret 4)
void __stdcall LayoutVisibleEntries(CB3CarouselComponent *w);        // 0xBCBA0 (ret 4)
bool CarouselCarHasColours();                    // 0xBDF90
int  FeVehicleIndexInClass(CgsID id, bool onlyEnabled);   // 0xBCA70 (cdecl): position among the class's (enabled) vehicles, -1 if absent
int  FeVehicleClassTextId(int page);                   // 0xBCEF0 (page=EAX): text id of a class of vehicles (VCLASS_)
bool __stdcall FeVehicleAvailable(CgsID id);        // 0xBD580 (ret 8): enabled, in the vehicle list and unlocked
#endif
