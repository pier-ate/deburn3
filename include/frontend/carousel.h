// CB3CarouselComponent: the row of cars that turns when the player picks another one (g_widgetMgr+0x61C0, size 0x268).
#ifndef FRONTEND_CAROUSEL_H
#define FRONTEND_CAROUSEL_H

#include "frontend/feheap.h"
#include "core/vec2.h"

class CB3CarouselComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xBD9A0
    void Release();                     // 0xBDA90
    void Update(int dt);                // 0xBD850 (this=EAX, dt on the stack, ret 4)
    // 0xBD5E0 (this=ESI=&g_carousel, cls=EAX, six stack args, ret 0x18): selects a car/page, clamping to an available vehicle, then sets up the list via Prepare
    void PrepareCarSelect(int cls, int mode, int sel, int n, bool f264, bool f265, int extra);
    bool Prepare(int a, int sel, int mode, bool c);   // 0xBD180 (this=EBX, a=EAX, three stack args, ret 0xC)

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

    struct Entry { char pad[3]; unsigned char unlocked; char pad2[8]; };    // 12 bytes
    char  m_0C[0x10 - 0x0C];
    Entry m_entriesA[20];               // +0x10
    Entry m_entriesB[20];               // +0x100
    char  m_1F0[0x234 - 0x1F0];
    int   m_kind;                        // +0x234 (4: use m_entriesB while m_state is 3 or 4)
    int   m_state;                      // +0x238 (0 = idle)
    float m_stateTime;                  // +0x23C
    int   m_prevPos;                    // +0x240
    int   m_pos;                        // +0x244
    int   m_count;                      // +0x248
    char  m_24C[0x258 - 0x24C];
    int   m_page;                       // +0x258
    int   m_mode;                       // +0x25C (9 = paged)
    char  m_260[0x268 - 0x260];
};


#include "cg1/cgsid.h"
void __stdcall FillCarouselEntries(CB3CarouselComponent *w);        // 0xBE250 (ret 4)
void __stdcall LayoutClassName(CB3CarouselComponent *w);        // 0xBCF50 (ret 4)
void __stdcall LayoutVisibleEntries(CB3CarouselComponent *w);        // 0xBCBA0 (ret 4)
bool CarouselCarHasColours();                    // 0xBDF90
int  FeVehicleIndexInClass(CgsID id, bool onlyEnabled);   // 0xBCA70 (cdecl): position among the class's (enabled) vehicles, -1 if absent
int  FeLobbyPageTextId(int page);                   // 0xBCEF0 (page=EAX): text id of the page title
bool __stdcall FeVehicleAvailable(CgsID id);        // 0xBD580 (ret 8): enabled, in the vehicle list and unlocked
#endif
