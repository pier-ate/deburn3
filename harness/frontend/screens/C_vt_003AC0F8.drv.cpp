// Harness driver for src/frontend/screens/C_vt_003AC0F8.cpp: the option-menu builder 0x8F580's
// call sites of the two initialisers.
#include "frontend/menuoption.h"
#include "core/textbank.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "frontend/randomunlock.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#define SS_GLOBALS
#include "screen_standins.h"

// Real callees: CgsIDToString 0x1AECC0 (valuedb_001), CIdList::IsEnabled/Find 0x1575A0/0x1575F0 (assets_007).
#include "../../../src/cg1/valuedb/valuedb_001.cpp"
#include "../../../src/assets/assets_007.cpp"
CIdList g_trackList;                    // 0x004D3000
CRandom g_feRandom;                     // 0x004D1FD8
bool    g_trackOpen[36];                // 0x0044D0CC
float   g_fe_572104[9];                 // 0x00572104
const CgsID g_trackVariants[kNumTrackVariants] = { 3, 4 };
// The real FindTrackIndex (0x158640, camera_001): cdecl with the id on the stack.
int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < kNumTrackVariants; i++) {
        if (g_trackVariants[i] == id)
            return i;
    }
    return -1;
}
void *volatile g_escape0F8[] = { &g_textBank, &g_trackList, &g_feRandom, g_trackOpen, g_fe_572104 };

// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
bool C_vt_003AB490::SetText(int style, const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK(text);
    g_ssSink[3] = style;
    g_ssSink[4] = (int)this;
    g_ssClob();
    g_ssSink[5] = (int)text;
    return true;
}
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
void C_vt_003AB4C8::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
{
    ALIGN_NEED();
    CONV_STACK(body);
    g_ssSink[6] = (int)header;
    g_ssSink[11] = header->columns;
    g_ssF[0] = centreX;
    XmmBusy1();
    g_ssF[1] = centreX;
    g_ssSink[7] = (int)body + (int)this;
    g_ssClob();
    g_ssSink[8] = (int)this;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void C_vt_003AB4C8::SetItem(int item, int on, float scale)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    g_ssF[2] = scale;
    XmmBusy5();
    g_ssF[3] = scale;
    g_ssSink[9] = item + on;
    g_ssClob();
}

extern const int g_choices[12];
const int g_choices[12] = { 0x3FF, 0x400 };
COptionRange g_range;
COption g_items[8];

// 0x79360: this=EDI (used twice after an opaque call, load/store only).
void C_vt_003AC0F8::Func_79360()
{
    ALIGN_NEED();
    AlignNeedLeaf0();
    AlignNeedLeaf1();
    int *p = (int *)g_ssPtr;
    g_ssClob();
    g_ssSink[0] = *(volatile int *)this;
    g_ssSink[1] = *((volatile int *)this + 1);
    g_ssSink[3] = *p;
    g_ssSink[4] = p[1];
}
// 0x79590: this on the stack, ret 4.
void C_vt_003AC0F8::Func_79590()
{
    CONV_STACK_THIS();
    ALIGN_NEED();
    AlignNeedLeaf2();
    AlignNeedLeaf3();
    g_ssSink[2] = (int)this;
    g_ssClob();
}
void C_vt_003AC0F8::Slot1() {}
C_vt_003AC0F8 g_s0F8;
CgsID PickRandomTrackA();

CgsID g_pickOut;
extern "C" __declspec(dllexport) void HarnessEntry(unsigned short count)
{
    g_s0F8.ShowMenuThreeCols(count);
    g_s0F8.ShowMenuTwoCols(count);
    g_pickOut = PickRandomTrackA();
    g_s0F8.Slot0();
    g_items[0].InitChoice(0x3DB, g_choices, 12, 0, 0);
    g_items[1].InitRange(&g_range, 0x3DC, 0, 0);
    g_items[2].InitChoice(0x3DE, g_choices, 2, 0, 0);
    g_items[3].InitRange(&g_range, 0x3DD, 0, 0);
    // Flow states 0x69FF0 / 0x6C720: edx = the menu screen.
    g_screenMgr.m_s0214.Reset();
    g_screenMgr.m_s30D0.Reset();
}
