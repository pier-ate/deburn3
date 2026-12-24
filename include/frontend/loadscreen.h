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
    char pad000[0x10];
    int  m_10;                          // +0x10 title text id of the series event screen (0x87AD0; 0x463C88, m18w)
    int  m_14;                          // +0x14 title text id of the prompt screens (0x87B40, 0x87C30; 0x463C8C, m18w)
    int  m_18;                         // +0x18 arrow value 0x87DE0 passes to SetArrow
    unsigned m_1c;                      // +0x1C bit flags of the rows the front end shows (0xE5270 walks bits 1..0x20)
    char pad020[0x24 - 0x20];
    unsigned m_24;                      // +0x24 row bits of the mask screen's prompt list (0x87600 tests 1/2/4/8; 0x463C9C)
    char pad028[0xC4 - 0x28];
    int  m_c4;                          // +0xC4 0x76110 and 0x87900 switch on it (0x463D3C)
    int  m_arrowDir;                    // +0xC8 arrow direction 0x87DE0 switches on (0x463D40)
    char pad0CC[0xE4 - 0xCC];
    int  m_listA[21];                   // +0xE4 (count at +0x35C)
    int  m_list0[5];                    // +0x138 thresholds (count at +0x35D)
    int  m_list1[21];                   // +0x14C ids, the next entry follows (count at +0x35E)
    int  m_list2[11];                   // +0x1A0 (count at +0x360)
    int  m_list3[11];                   // +0x1CC (count at +0x360)
    int  m_list7[0x44];                 // +0x1F8 (count at +0x363)
    int  m_list4[11];                   // +0x308 (count at +0x361)
    int  m_list5[6];                    // +0x334 (count at +0x362)
    int  m_list6[4];                    // +0x34C (count at +0x364)
    union {
        signed char m_count[12];        // +0x35C one entry count per list (index = list step)
        struct {
            char pad35C;
            signed char m_n0;           // +0x35D
            signed char m_n1;           // +0x35E
            char pad35F;
            signed char m_n2;           // +0x360
            signed char m_n3;           // +0x361
            signed char m_n4;           // +0x362
            char pad363;
            signed char m_n5;           // +0x364
        };
    };
    int  m_used[12];                    // +0x368 rows already shown per list (0xE66B0 subtracts them from m_count)
    int  m_398;                        // +0x398 the list the menu starts on (-1 = none)
    bool m_dirty;                       // +0x39C
};
extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
extern bool g_fe_464015;                        // 0x00464015 (= g_frontEndRequest+0x39D; CB3FrontEnd::Reset sets it, flow_003 reads it)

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

// The block 0x60EE0 configures (this=EAX; p120_fe, placeholder layout).
struct CLoadScreenBlock
{
    const unsigned short *m_00;         // +0x00 (p172_fe: replaces pad00[0x0C])
    const unsigned short *m_04;         // +0x04
    const unsigned short *m_08;         // +0x08
    int  m_0C;                          // +0x0C
    int  m_10;                          // +0x10 (p177_fe: replaces pad10[4])
    int  m_14;                          // +0x14
    int  m_18;                          // +0x18 (p222_fe: replaces pad18[4])
    int  m_1C;                          // +0x1C
    int  m_20;                          // +0x20
    int  m_24;                          // +0x24 (p177_fe: replaces pad24[0xC4 - 0x24])
    int  m_28[7];                       // +0x28 running totals
    int  m_44[7];                       // +0x44 the totals before the last update
    int  m_60;                          // +0x60
    int  m_64;                          // +0x64
    int  m_68;                          // +0x68
    signed char m_6C;                   // +0x6C
    char pad6D[3];
    unsigned char m_70;                 // +0x70
    unsigned char m_71;                 // +0x71
    unsigned char m_72;                 // +0x72 (p192_fe)
    unsigned char m_73;                 // +0x73
    unsigned char m_74;                 // +0x74 (p213_fe)
    unsigned char m_75;                 // +0x75
    char pad76[0xC4 - 0x76];
    int  m_C4;                          // +0xC4
    int  m_C8;                          // +0xC8 (p222_fe: replaces padC8[8])
    char padCC[0xD0 - 0xCC];
    bool m_D0;                          // +0xD0
    char padD1;
    bool m_D2;                          // +0xD2
    char padD3;
    bool m_D4;                          // +0xD4
    char padD5;
    unsigned char m_D6;                 // +0xD6
    char padD7[2];
    unsigned char m_D9;                 // +0xD9
    bool m_DA;                          // +0xDA
    signed char m_DB;                   // +0xDB
    signed char m_DC;                   // +0xDC
    unsigned char m_DD;                 // +0xDD
    char padDE;
    unsigned char m_DF;                          // +0xDF
    char padE0;
    unsigned char m_E1;                          // +0xE1
    unsigned char m_E2;                          // +0xE2
};
#include <stddef.h>
typedef char CheckOff_LS_C4[offsetof(CLoadScreenBlock, m_C4) == 0xC4 ? 1 : -1];
typedef char CheckOff_LS_D0[offsetof(CLoadScreenBlock, m_D0) == 0xD0 ? 1 : -1];
typedef char CheckOff_LS_DF[offsetof(CLoadScreenBlock, m_DF) == 0xDF ? 1 : -1];
typedef char CheckOff_LS_DD[offsetof(CLoadScreenBlock, m_DD) == 0xDD ? 1 : -1];
typedef char CheckOff_LS_6C[offsetof(CLoadScreenBlock, m_6C) == 0x6C ? 1 : -1];
typedef char CheckOff_LS_18[offsetof(CLoadScreenBlock, m_18) == 0x18 ? 1 : -1];
typedef char CheckOff_LS_C8[offsetof(CLoadScreenBlock, m_C8) == 0xC8 ? 1 : -1];
void Func_60F60(CLoadScreenBlock *block);                           // 0x60F60 (block=EAX)
void Func_611F0(CLoadScreenBlock *block);                           // 0x611F0 (block=EAX)
void Func_60EE0(CLoadScreenBlock *block);                           // 0x60EE0 (block=EAX)
void *FindLoadScreenRacerInfo();
void Func_61420(CLoadScreenBlock *block);                           // 0x61420 (block=EAX)
void Func_615D0(CLoadScreenBlock *block);                           // 0x615D0 (block=ESI)
void Func_617D0(CLoadScreenBlock *block);                           // 0x617D0 (block=ESI; p213_fe)
void Func_610D0(CLoadScreenBlock *block);                           // 0x610D0 (block=ESI; p192_fe)
void Func_60DC0(CLoadScreenBlock *block);                           // 0x60DC0 (block=ESI; p177_fe)
void Func_61CF0(bool flag, CLoadScreenBlock *block);               // 0x61CF0 (flag=AL, block=ECX; p177_fe)
void Func_61930(CLoadScreenBlock *block);                           // 0x61930 (block=EAX; p172_fe)
void Func_61A20(CLoadScreenBlock *block);                           // 0x61A20 (block=EAX)
void Func_61AA0(CLoadScreenBlock *block);                           // 0x61AA0 (block=EAX)
extern const int g_goalCarTable[20];                                // 0x0039FB00 (.rdata; key per goal)
// 0x627B0 (plain=AL, key=EDI, req and cur on the stack, ret 8).
int __stdcall FindGoalSlot(CFrontEndRequest *req, int cur, int key, bool plain);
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
