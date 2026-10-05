// Front-end request block (0x00463C78) and the car-slot texture tables (0x00464018), as
// the load-screen TU (src/frontend/loadscreen.cpp, config/tu_split.csv tu 119) uses them.
// Placeholder names; only the fields these functions touch are declared.
#ifndef FRONTEND_LOADSCREEN_H
#define FRONTEND_LOADSCREEN_H

#include "core/defs.h"
#include "cg1/wstring.h"
#include "track/texdict.h"
#include "game/savegame.h"

// The menu-selection block: sorted/id lists the menu cycles through (g_frontEndRequest).
struct CFrontEndRequest
{
    void Func_61E40();                  // 0x61E40 (this ESI; p36_fe: caches session-dependent flags in the block)
    char pad000[0x138];
    int  m_list0[5];                    // +0x138 thresholds (count at +0x35D)
    int  m_list1[21];                   // +0x14C ids, the next entry follows (count at +0x35E)
    int  m_list2[11];                   // +0x1A0 (count at +0x360)
    int  m_list3[11];                   // +0x1CC (count at +0x360)
    char pad1F8[0x308 - 0x1F8];
    int  m_list4[11];                   // +0x308 (count at +0x361)
    int  m_list5[6];                    // +0x334 (count at +0x362)
    int  m_list6[4];                    // +0x34C (count at +0x364)
    char pad35C;
    signed char m_n0;                   // +0x35D
    signed char m_n1;                   // +0x35E
    char pad35F;
    signed char m_n2;                   // +0x360
    signed char m_n3;                   // +0x361
    signed char m_n4;                   // +0x362
    char pad363;
    signed char m_n5;                   // +0x364
    char pad365[0x39C - 0x365];
    bool m_dirty;                       // +0x39C
};
extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78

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
void FormatWithText(const UTF16 *const *text, const UTF16 *fmt, UTF16 *dst);   // 0x62B00
void LoadFeSlotTextures(SCarSlotTextures *slots);                  // 0x62D60 (slots=EAX)
void __stdcall LoadHudSlotTextures(SCarSlotTextures *slots);       // 0x62DA0
int NextList0(CFrontEndRequest *req, bool plain, int cur);         // 0x62830
int NextList1(CFrontEndRequest *req, bool plain, int cur);         // 0x62880
int NextList2(CFrontEndRequest *req, bool plain, int cur);         // 0x628D0
int NextList3(CFrontEndRequest *req, bool plain, int cur);         // 0x62920
int NextList6(CFrontEndRequest *req, bool plain, int cur);         // 0x62970
int NextList4(CFrontEndRequest *req, bool plain, int cur);         // 0x629C0
int NextList5(CFrontEndRequest *req, bool plain, int cur);         // 0x62A10

// The block 0x60EE0 configures (this=EAX; p120_fe, placeholder layout).
struct CLoadScreenBlock
{
    const unsigned short *m_00;         // +0x00 (p172_fe: replaces pad00[0x0C])
    const unsigned short *m_04;         // +0x04
    const unsigned short *m_08;         // +0x08
    int  m_0C;                          // +0x0C
    char pad10[4];
    int  m_14;                          // +0x14
    char pad18[4];
    int  m_1C;                          // +0x1C
    int  m_20;                          // +0x20
    char pad24[0xC4 - 0x24];
    int  m_C4;                          // +0xC4
    char padC8[0xD0 - 0xC8];
    bool m_D0;                          // +0xD0
    char padD1[3];
    bool m_D4;                          // +0xD4
    char padD5[0xDF - 0xD5];
    unsigned char m_DF;                          // +0xDF
    char padE0;
    unsigned char m_E1;                          // +0xE1
    unsigned char m_E2;                          // +0xE2
};
void Func_60EE0(CLoadScreenBlock *block);                           // 0x60EE0 (block=EAX)
void *FindLoadScreenRacerInfo();
void Func_61930(CLoadScreenBlock *block);                           // 0x61930 (block=EAX; p172_fe)
void Func_61A20(CLoadScreenBlock *block);                           // 0x61A20 (block=EAX)
void Func_61AA0(CLoadScreenBlock *block);                           // 0x61AA0 (block=EAX)
extern const int g_goalCarTable[20];                                // 0x0039FB00 (.rdata; key per goal)
// 0x627B0 (plain=AL, key=EDI, req and cur on the stack, ret 8).
int __stdcall FindGoalSlot(CFrontEndRequest *req, int cur, bool plain, int key);
struct CFeFade;
void FeStartScreenForward(CFeFade *fade, int result, bool flag);       // 0x63A80 (fade=EAX, result=ECX, flag=DL)
                                    // 0x61570

void ResetMenuSelection(CFrontEndRequest *req);            // 0x62B40 (req=EAX; p124_fe)
void Func_61F20(char *table);                              // 0x61F20 (table=EBX; p124_fe)
int __stdcall FindCarOfClass(CFrontEndRequest *req, bool plain, int cls, int cur);   // 0x62A60 (plain=AL, req=EBX, cls=EDI, cur on the stack; p124_fe)

void Func_61370(CLoadScreenBlock *block);                          // 0x61370 (block=EAX)
void Func_61BF0(CFrontEndRequest *request);                        // 0x61BF0 (request=EAX; p172_fe; tail-jumped from 0x14F94)
void ResetFrontEndRequest(CFrontEndRequest *request);              // 0x61B20 (request=EAX)

#endif
