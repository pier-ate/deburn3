// Front-end request block (0x00463C78) and the car-slot texture tables (0x00464018), as
// the load-screen TU (src/frontend/loadscreen.cpp, config/tu_split.csv tu 119) uses them.
// Placeholder names; only the fields these functions touch are declared.
#ifndef FRONTEND_LOADSCREEN_H
#define FRONTEND_LOADSCREEN_H

#include "core/defs.h"
#include "cg1/wstring.h"
#include "track/texdict.h"
#include "game/savegame.h"

#include "frontend/frontendrequest.h"            // CFrontEndRequest, g_frontEndRequest (p3x)

// Texture name tables (.rdata 0x0038A280 / 0x0038A4C0) and the slots' texture pointer tables.
enum { kNumFeSlotTextures = 143, kNumHudSlotTextures = 30 };
extern const char *const g_feSlotTexNames[kNumFeSlotTextures];     // 0x0038A280
extern const char *const g_hudSlotTexNames[kNumHudSlotTextures];   // 0x0038A4C0

struct SCarSlotTextures
{
    char      pad[0x400];
    CTexture *m_fe[kNumFeSlotTextures];     // +0x400
    CTexture *m_hud[kNumHudSlotTextures];   // +0x63C
};

// 0x1B760 (profile=ESI, delta=EDI, two stack args, ret 8; profile_001, not yet decompiled).
void __stdcall ProfileAdd(int delta, SProfileRecord *profile, int a, int b);
// 0x62470 (ret 4; not yet decompiled): rebuilds the menu lists of the request block.
void __stdcall RefreshMenuLists(CFrontEndRequest *req);

void __stdcall ApplyPendingProfile(CFrontEndRequest *req, int delta, int a, int b);   // 0x61E00
// A text argument of FormatWithText, built in the argument list (the callers pass its address in EAX). k2o.
struct CUniText
{
    const UTF16 *text;
    CUniText(const UTF16 *t) { text = t; }
};
void FormatWithText(UTF16 *dst, const UTF16 *fmt, const CUniText &text);   // 0x62B00
void LoadFeSlotTextures(SCarSlotTextures *slots);                  // 0x62D60 (slots=EAX)
void __stdcall LoadHudSlotTextures(SCarSlotTextures *slots);       // 0x62DA0
int NextList0(CFrontEndRequest *req, int cur, bool plain);         // 0x62830
int NextList1(CFrontEndRequest *req, int cur, bool plain);         // 0x62880
int NextList2(CFrontEndRequest *req, int cur, bool plain);         // 0x628D0
int NextList3(CFrontEndRequest *req, int cur, bool plain);         // 0x62920
int NextList6(CFrontEndRequest *req, int cur, bool plain);         // 0x62970
int NextList4(CFrontEndRequest *req, int cur, bool plain);         // 0x629C0
int NextList5(CFrontEndRequest *req, int cur, bool plain);         // 0x62A10

#include <stddef.h>
// The result layouts Func_61FC0 picks from: each fills g_frontEndRequest for one kind of race.
void Func_60F60(CFrontEndRequest *block);                           // 0x60F60 (block=EAX)
void Func_611F0(CFrontEndRequest *block);                           // 0x611F0 (block=EAX)
void Func_60EE0(CFrontEndRequest *block);                           // 0x60EE0 (block=EAX)
void *FindLoadScreenRacerInfo();
void Func_61420(CFrontEndRequest *block);                           // 0x61420 (block=EAX)
void Func_615D0(CFrontEndRequest *block);                           // 0x615D0 (block=ESI)
void Func_617D0(CFrontEndRequest *block);                           // 0x617D0 (block=ESI; p213_fe)
void Func_610D0(CFrontEndRequest *block);                           // 0x610D0 (block=ESI; p192_fe)
void Func_60DC0(CFrontEndRequest *block);                           // 0x60DC0 (block=ESI; p177_fe)
void Func_61CF0(bool flag, CFrontEndRequest *block);               // 0x61CF0 (flag=AL, block=ECX; p177_fe)
void Func_61930(CFrontEndRequest *block);                           // 0x61930 (block=EAX; p172_fe)
void Func_61A20(CFrontEndRequest *block);                           // 0x61A20 (block=EAX)
void Func_61AA0(CFrontEndRequest *block);                           // 0x61AA0 (block=EAX)
extern const int g_goalCarTable[20];                                // 0x0039FB00 (.rdata; key per goal)
// 0x627B0 (plain=AL, key=EDI, req and cur on the stack, ret 8).
int __stdcall FindGoalSlot(CFrontEndRequest *req, int cur, int key, bool plain);
struct CFeFade;
void FeStartScreenForward(CFeFade *fade, int result, bool flag);       // 0x63A80 (fade=EAX, result=ECX, flag=DL)
                                    // 0x61570

void ResetMenuSelection(CFrontEndRequest *req);            // 0x62B40 (req=EAX; p124_fe)
void Func_61F20(char *table);                              // 0x61F20 (table=EBX; p124_fe)
int __stdcall FindCarOfClass(CFrontEndRequest *req, bool plain, int cls, int cur);   // 0x62A60 (plain=AL, req=EBX, cls=EDI, cur on the stack; p124_fe)

void Func_61370(CFrontEndRequest *block);                          // 0x61370 (block=EAX)
void Func_61BF0(CFrontEndRequest *request);                        // 0x61BF0 (request=EAX; p172_fe; tail-jumped from 0x14F94)
void ResetFrontEndRequest(CFrontEndRequest *request);              // 0x61B20 (request=EAX)

#endif
