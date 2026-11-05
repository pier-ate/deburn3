// esc485: stand-ins with the game's conventions for the callees unresaudit.py listed as unresolved (opaque cdecl
// calls under /FORCE:UNRESOLVED) in this TU (esc482's lever).
#include "common/pin.h"
#include "core/conv.h"
#include "traffic/carview.h"
#include "vehicle/playercar.h"
#include "audio/trackaudio.h"

static void (*volatile g_pcrCalleeClob)();
static const void *volatile g_pcrCalleeSink[12];
static volatile int g_pcrCalleeInt;

// 0x0040F270: AddCarAlarm's `this` is pushed (0x123000), so the address is taken.
CTrackAudio g_trackAudio;
void *volatile harness_escape_pcrCallees[] = { &g_trackAudio };

// esc490: 0x0040AF40 / 0x0040AF50, pushed by Func_123FD0 (0x124776/0x12477D) for CVec4::operator*=(const CVec4 &)
// (values from the XBE: (1, 4, 1, 0) and (1, 0, 1, 0)).
CVec4 g_debrisScaleA = CVec4(_mm_setr_ps(1.0f, 4.0f, 1.0f, 0.0f));
CVec4 g_debrisScaleB = CVec4(_mm_setr_ps(1.0f, 0.0f, 1.0f, 0.0f));

// esc493: a second caller of CVec4::operator*=(const CVec4 &) 0x328B0, shaped as SpawnDebrisPiece's site
// (0x12FD6D: push 0x40AF40, result unused). With Func_123FD0 as the only caller in this harness the COMDAT
// copy took its operand in EDX (caller-pop, no realign); the game's copy (7 sites) has it on the stack, ret 4.
#pragma inline_depth(0)
extern "C" __declspec(dllexport) __declspec(noinline) void HarnessDebrisScale(CVec4 *v)
{
    *v *= g_debrisScaleA;
}
#pragma inline_depth()

// 0x00125CF0 CCarView::Func_125CF0 (this=ESI, flag on the stack, ret 4, leaf): the real body, a copy of
// src/traffic/C_vt_003B1188.cpp's. Caller 0x12335B in 0x123000.
bool CCarView::Func_125CF0(bool flag)
{
    char tmp2;
    {
        int i;
        {
            if (m_212) {
                tmp2 = m_190;
                int v = 0xFF & (unsigned) tmp2;
                if (v >= 0) {
                    if (v <= 0x20)
                        return true;
                }
            }
            if (flag) {
                i = m_numWheels;
                if (i) {
                    int w;
                    do {
                        i--;
                        if (m_wheels[i].m_63) {
                            if (m_damage->m_4AC[i] != 3) {
                                char tmp9 = m_wheels[i].m_60;
                                unsigned long tmp8 = tmp9;
                                w = tmp8 & 0xFF;
                                if (w >= 0) {
                                    if (w >= 0 && w <= 0x20)
                                        return true;
                                }
                            }
                        }
                    } while (i != 0);
                }
            }
        }
    }
    return false;
}

// 0x00104A90 CPlayerCar::Func_104A90 (this=ECX, arg on the stack, ret 4: declared thiscall, virtual slot 0,
// pinned). Caller 0x1178BD in 0x117870 (`push ecx; mov ecx,esi; call`). Calls out.
typedef void (CPlayerCar::*PFN_104A90)(int);
PIN_METHOD(CPlayerCar, Func_104A90, PFN_104A90);
void CPlayerCar::Func_104A90(int arg)
{
    CONV_STACK(arg);
    g_pcrCalleeSink[0] = this;
    g_pcrCalleeInt = arg;
    g_pcrCalleeClob();
}

// 0x00107950 BoxContactTriangles: ten stack arguments, caller-pop, returns AL (caller 0x109F34 in 0x109EA0).
// The real one writes point/normal/a/b/push and surf: every pointer escapes here.
bool BoxContactTriangles(void *box, CMatrix *m, void *prev, void *list, CVec4 *point, CVec4 *normal, void *surf,
                         CVec4 *a, CVec4 *b, CVec4 *push)
{
    CONV_STACK(box); CONV_STACK(m); CONV_STACK(prev); CONV_STACK(list); CONV_STACK(point);
    CONV_STACK(normal); CONV_STACK(surf); CONV_STACK(a); CONV_STACK(b); CONV_STACK(push);
    g_pcrCalleeSink[0] = box; g_pcrCalleeSink[1] = m; g_pcrCalleeSink[2] = prev; g_pcrCalleeSink[3] = list;
    g_pcrCalleeSink[4] = point; g_pcrCalleeSink[5] = normal; g_pcrCalleeSink[6] = surf; g_pcrCalleeSink[7] = a;
    g_pcrCalleeSink[8] = b; g_pcrCalleeSink[9] = push;
    g_pcrCalleeClob();
    return g_pcrCalleeInt != 0;
}
