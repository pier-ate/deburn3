// Stand-ins for 0x18D790's callees (p217_veh).
#include "common/align.h"
#include "core/conv.h"
#include "ai/airoad.h"
#include "camera/cameratuning.h"
#include "game/raceobj.h"
#include "vehicle/crashprops.h"
#include "gamemodes/modes007.h"
#include "world/worldenv.h"

static void (*volatile g_fpP)();
static volatile int g_sP;
static void *volatile g_pP;

int g_pickupState[10];                                  // 0x0073A164
char g_64ACE8[0x40];                                    // 0x0064ACE8
CB3Game g_game;                                        // 0x004A71A0
void *volatile harness_escape217[] = { g_pickupState, g_64ACE8, &g_game };

// 0x174960 (idxp=EAX, ctx=ESI, four stack args, caller-pop)
#define VM_KEYACQ_REAL
#ifndef VM_KEYACQ_REAL
bool KeyAcquire(CKeyHandle **hp, unsigned char *flag, float *out, bool alt, unsigned short *idxp, CKeyCtx *ctx)
{
    CONV_STACK(hp); CONV_STACK(flag); CONV_STACK(out); CONV_STACK(alt);
    g_sP = *idxp;
    g_fpP();
    g_sP = ((int *)ctx)[0];
    g_sP = ((int *)ctx)[1];
    g_pP = hp; g_pP = flag; g_pP = out;
    *hp = 0; *flag = 0; *out = 0.0f; g_sP = alt;
    return g_sP != 0;
}
// 0x174740 (node=EAX, this and out on the stack, ret 8, aligned frame)
void CRoadSeg::Point(unsigned short node, CVec4 *out)
{
    CONV_STACK_THIS(); CONV_STACK(out);
    g_sP = node;
    ALIGN_NEED();
    g_fpP();
    out->x = 1.0f;
    out->v = _mm_setzero_ps();
}
#endif
// 0x10E550 (index=EAX, records=EDX)
void ClearRecordSpeed(int index, CCrashRecords *records)
{
    records->rec[index].f[0] = -1.0f;   // esc77: the game's shape (crashprops.cpp, MATCH): records=EDX via the imul copy
    g_sP = index;
    g_fpP();
}
// 0x17FF0 (this=ECX, player=EDX, level=XMM0, mask on the stack, ret 4)
// esc357: the real body (game_005.cpp, MATCH, CanRumble inline); the esc77 shape (g_sP for the globals and
// CanRumble) came out player=EAX, this on the stack, ret 8.
int g_557A70;                                           // 0x00557A70
void CInput::SetLargeHold(char player, float level, unsigned mask)
{
    if (rumbleOff || g_noFrontEndReturn || g_557A70)
        return;
    if (CanRumble(player, mask) && level != largeHold[player])
        largeHold[player] = level * 0.9f;
}

// 0xBFB50 (dir=EAX, up=ECX, hidden return slot in EBX) and 0x40AE0 (ret 4), for Func_18E3E0.
#include "core/matrix.h"
// esc691: the real LookBasis (a case file including src/frontend/widgets/carstats.cpp, VM_LOOKBASIS_REAL) was
// tried and rejected: Func_18E3E0 153 -> 152 but Func_18DA00 19 -> 97 (carstats.cpp resolves another callee).
#ifndef VM_LOOKBASIS_REAL
CMatrix LookBasis(const CVec4 &dir, const CVec4 &up)
{
    CMatrix m;
    ALIGN_NEED();
    g_sP = (int)&dir;
    g_pP = (void *)&up;
    g_fpP();
    m.row[0] = up;
    m.row[2] = dir;
    m.row[1] = dir;
    return m;
}
#endif
void __stdcall NormaliseLook(CMatrix *m) { CONV_STACK(m); ALIGN_NEED(); g_pP = m; g_fpP(); }
