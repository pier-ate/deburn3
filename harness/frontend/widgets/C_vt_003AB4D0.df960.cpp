// Stand-ins for src/frontend/widgets/C_vt_003AB4D0.cpp 0xDF960 (p496_fe): the const tables the
// picker reads per layout row (raw storage keeps the loads), IsSpecialEvent
// (cdecl), FormatInt (value=EAX, dst/fmt on the stack), the badge texture pointer at 0x464504 and
// Utf8ToUnicodeChecked's real body (dst=EAX, src=EDX). sprintf is in the .sprintf.nogl.cpp file.
#include "core/inobject.h"
#include "frontend/C_vt_003AB4D0.h"
#include "assets/events.h"
#include "camera/tracktables.h"
#include "score/scoremessage.h"
#include "common/pin.h"
#include "core/conv.h"

static void (*volatile g_dfClob)();
static volatile int g_dfSink[8];

extern "C" unsigned char g_pickReverseStorage[64];
extern "C" int g_pickTitleTextStorage[64];
extern "C" unsigned char g_pickKindIdxStorage[64];
extern "C" int g_pickKindModeStorage[64];
unsigned char g_pickReverseStorage[64] = { 1, 0, 1 };
int g_pickTitleTextStorage[64] = { 3, 4, 5 };
unsigned char g_pickKindIdxStorage[64] = { 1, 2, 3 };
int g_pickKindModeStorage[64] = { 0x2F, 0, 0x30 };
#pragma comment(linker, "/alternatename:?g_pickReverse@@3QBEB=_g_pickReverseStorage")
#pragma comment(linker, "/alternatename:?g_pickTitleText@@3QBHB=_g_pickTitleTextStorage")
#pragma comment(linker, "/alternatename:?g_pickKindIdx@@3QBEB=_g_pickKindIdxStorage")
#pragma comment(linker, "/alternatename:?g_pickKindMode@@3QBHB=_g_pickKindModeStorage")
void *volatile g_dfEsc[] = { g_pickReverseStorage, g_pickTitleTextStorage, g_pickKindIdxStorage,
                             g_pickKindModeStorage };

struct CTexture;
#define g_feTexture464504 IN_OBJECT(g_carSlots, 0x4ec, struct CTexture **)  // 0x00464504
void *volatile g_dfEscTex[] = { &g_feTexture464504 };   // i1w: inside g_carSlots (+0x4EC), whose address the game takes

// 0x158610: cdecl, the id's two dwords on the stack.
bool IsSpecialEvent(CgsID id)
{
    g_dfSink[2] = (int)id;
    g_dfSink[3] = (int)(id >> 32);
    g_dfClob();
    return g_dfSink[4] != 0;
}

// 0x589E0 FormatInt: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_dfSink[5] = *value;
    g_dfSink[6] = (int)dst;
    g_dfSink[7] = (int)fmt;
    g_dfClob();
}

// 0x1B2CE0 Utf8ToUnicodeChecked: the real body gives the real convention.
#define Utf8ToUnicode Utf8ToUnicode_Unused
#include "../../../src/cg1/string/unicode.cpp"
