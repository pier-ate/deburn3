// Screen members and fields used by the wave-3 W3B front-end TUs that frontend/screenmgr.h does
// not declare yet. MERGE ITEM (W3A / header owner): the functions below become members of the
// named screen classes (the screen is `this`), and the g_fe_<va> globals become fields of the
// screens inside g_screenMgr (0x559390); the field offsets are given per global.
#ifndef FRONTEND_SCREENEXT_H
#define FRONTEND_SCREENEXT_H

#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "audio/sfxplayer.h"

// ---- C_vt_003ABED4 (g_screenMgr+0x18F0, 0x55AC80) -----------------------------------------
// 0x83500: activation (this=EBX, no stack arguments).
void ActivateScreen_003ABED4(C_vt_003ABED4 *screen);
extern int g_fe_55B5BC;                 // +0x93C
extern int g_fe_55B5C0;                 // +0x940
extern int g_fe_55B638;                 // +0x9B8
extern int g_fe_55B63C;                 // +0x9BC
extern int g_fe_55B640;                 // +0x9C0

// ---- C_vt_003AC0C8 (g_screenMgr+0x1834, 0x55ABC4) -----------------------------------------
// 0x85170: activation (this=EAX); resets the cursor (+4) and sets the item count (+6) to 4.
void ActivateScreen_003AC0C8(C_vt_003AC0C8 *screen);
extern unsigned short g_fe_55ABC8;      // +0x4 the cursor

// ---- C_vt_003ABFA4 (g_screenMgr+0x9518, 0x5628A8) -----------------------------------------
// 0xA66A0: activation (this on the stack, ret 4). Heads the TU after online/C_vt_003ABDFC.cpp.
void __stdcall ActivateScreen_003ABFA4(C_vt_003ABFA4 *screen);

// ---- C_vt_003ABE5C (g_screenMgr+0x17D0, 0x55AB60) -----------------------------------------
// 0x7E960: activation (this on the stack, ret 4).
void __stdcall ActivateScreen_003ABE5C(C_vt_003ABE5C *screen);
extern int g_fe_55AB64;                 // +0x4 the selected item

// ---- C_vt_003AC00C (g_screenMgr+0xC14, 0x559FA4) -----------------------------------------
// 0x73AE0 (screens_006): activation (this on the stack, ret 4; returns true).
bool __stdcall ActivateScreen_003AC00C(C_vt_003AC00C *screen);

// ---- C_vt_003AB5A0, the button-prompt bar (g_widgetMgr+0xE70) --------------------------------
// 0xCD2A0: moves the cursor with up/down and returns the chosen prompt's result (15 = nothing).
// this=EDI, player and accept on the stack, ret 8. MERGE ITEM: a member of C_vt_003AB5A0 and the
// last function of C_vt_003AB5A0.cpp (split correction: that TU ends at 0xCD350).
int __stdcall PollPromptBar(C_vt_003AB5A0 *bar, char player, bool accept);

// ---- CSfxPlayer (include/audio/sfxplayer.h; audio owner) -------------------------------------
// MERGE ITEM: CSfxPlayer::Func_141480 (this=EAX), the "back" counterpart of Func_141440.
void SfxFunc_141480(CSfxPlayer *sfx);

// ---- CLink (include/game/raceobj.h; game owner) ---------------------------------------------
// MERGE ITEM: CLink +0x70 is a vehicle CgsID (passed to FindVehicleIndex by 0x73AE0).
#include "core/defs.h"
inline CgsID FeLinkVehicleId(const CLink *link) { return *(const CgsID *)((const char *)link + 0x70); }

#endif
