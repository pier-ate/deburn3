// Front-end widget C_vt_003AB478 (config/tu_split.csv tu 284, 0xB8850-0xB9620, .CRT$XCU segment
// 269: headers H1 H2 H3 H5 H4 H6). Only slot 0 is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB478.h"
#include "frontend/femisc.h"
#include "render/trails.h"
#include "core/maths.h"
#include "core/vec2.h"
#include "core/vec4.h"
#include "frontend/feicons.h"
#include "audio/sfxplayer.h"
#include "frontend/fecommon.h"
#include <stddef.h>

// FUNCTION: 0x000b89e0
// Slot 0: advance the timer and re-lay out in mode 7, or while 0x4D4244 is 0x17.
// The I11 slot 0 argument is a float frame time (CFeWidget declares it int; merge item).
void C_vt_003AB478::Slot0(int arg)
{
    if (m_mode == 7 || g_fe_4D4244 == 0x17) {
        m_time += *(float *)&arg;
        Layout();
    }
}

// FUNCTION: 0x000b8a10 (NONMATCHING only the prologue: orig stores m_active=bl right after xor ebx,ebx before loading [this+0xc]; we hoist the load above the store; tried: plain, volatile store, char store, int zero)
// Slot 1: frees the widget's five heap blocks (four on its first layer, one on the next).
void C_vt_003AB478::Release()
{
    m_active = false;
    if (Raw<void *>(0x0C)) {
        g_feTexDict.FreeInline(Raw<void *>(0x0C), m_layer);
        Raw<void *>(0x0C) = 0;
    }
    if (Raw<void *>(0x10)) {
        g_feTexDict.FreeInline(Raw<void *>(0x10), m_layer);
        Raw<void *>(0x10) = 0;
    }
    if (Raw<void *>(0x14)) {
        g_feTexDict.FreeInline(Raw<void *>(0x14), m_layer);
        Raw<void *>(0x14) = 0;
    }
    if (Raw<void *>(0x18)) {
        g_feTexDict.FreeInline(Raw<void *>(0x18), m_layer + 1);
        Raw<void *>(0x18) = 0;
    }
    if (Raw<void *>(0x1C)) {
        g_feTexDict.FreeInline(Raw<void *>(0x1C), m_layer + 1);
        Raw<void *>(0x1C) = 0;
    }
}

// FUNCTION: 0x000b95b0 (NONMATCHING only the scheduling of `mov dl,1`: orig emits it after the 0x65 byte store, we hoist it above the 0x20 store; tried: chained bool assign, char/unsigned char stores, a local `one`)
// Registers the widget (6 layers) and clears its state; the layout is still raw offsets.
void C_vt_003AB478::Init()
{
    Register(6);
    Raw<int>(0x20) = 0;
    Raw<int>(0x4C) = 0;
    Raw<int>(0x50) = 0;
    Raw<int>(0x54) = 0;
    Raw<int>(0x58) = 0;
    Raw<bool>(0x65) = false;
    Raw<bool>(0x66) = Raw<bool>(0x67) = true;
    Raw<int>(0x24) = 0;
    Raw<int>(0x38) = 0;
    Raw<int>(0x28) = 0;
    Raw<int>(0x3C) = 0;
    Raw<int>(0x2C) = 0;
    Raw<int>(0x40) = 0;
    Raw<int>(0x30) = 0;
    Raw<int>(0x44) = 0;
    Raw<int>(0x34) = 0;
    Raw<int>(0x48) = 0;
}

extern float g_fe_56FCA4;               // 0x56FCA4

// FUNCTION: 0x000b8850 (NONMATCHING: the driver is not an aligned provider so the `push ecx` pad is missing; mode-7 arm stores 0x58 before 0x6c; the `mov ecx,[eax+0x7c]` of the mode 3/11/10/9 test is issued after the 1.0f load and before the 0x74 store in the original; store order 48,5c,4c,60,50,64,54,68,58,6c matches the other arm; tried: plain m_mode (forwarded, cmp ecx), char stores, volatile mode reads, 4 store orders)
// Resets the widget for `mode` and loads that mode's colour/size tuning (the trail definitions
// at g_trailDefs[6] and constants), then lays it out.
bool C_vt_003AB478::Setup(int mode, int arg)
{
    Raw<volatile int>(0x7C) = mode;
    Raw<char>(0x0A) = 1;
    Raw<char>(0x0B) = 0;
    m_time = 0.0f;
    Raw<int>(0x78) = arg;
    Raw<int>(0x20) = 0;
    Raw<char>(0x24) = 0;
    const float *d = (const float *)&g_trailDefs[6];
    if (Raw<volatile int>(0x7C) == 7) {
        Raw<float>(0x48) = d[5];
        Raw<float>(0x5C) = 2.5f;
        Raw<float>(0x4C) = d[6];
        Raw<float>(0x60) = 2.0f;
        Raw<float>(0x50) = d[7];
        Raw<float>(0x64) = 2.0f;
        Raw<float>(0x54) = d[8];
        Raw<float>(0x68) = -1.0f;
        Raw<float>(0x58) = d[9];
        Raw<float>(0x6C) = -1.0f;
        Raw<float>(0x74) = g_fe_56FCA4;
        Func_B8BC0();
        return true;
    }
    Raw<float>(0x48) = d[0];
    Raw<float>(0x5C) = 2.5f;
    Raw<float>(0x4C) = d[1];
    Raw<float>(0x60) = 2.0f;
    Raw<float>(0x50) = d[2];
    Raw<float>(0x64) = 2.0f;
    Raw<float>(0x54) = d[3];
    Raw<float>(0x68) = -1.0f;
    Raw<float>(0x58) = d[4];
    Raw<float>(0x6C) = -1.0f;
    Raw<float>(0x74) = 1.0f;
    int m = Raw<volatile int>(0x7C);
    if (m == 3 || m == 11 || m == 10 || m == 9) {
        Raw<float>(0x48) += 4.0f;
        Raw<float>(0x4C) += 4.0f;
        Raw<float>(0x50) += 4.0f;
    }
    Func_B8BC0();
    return true;
}


// Layout tables (.rdata 0x3956E0 / 0x395708): per-element fade duration and heap layer offset.
static const float kLayoutFadeTime[5] = { 0.3f, 0.3f, 0.3f, 0.25f, 0.6f };
static const unsigned char kLayoutLayer[5] = { 0, 0, 0, 1, 1 };
extern float g_fe_56FCA0;               // 0x0056FCA0

// The members of the widget Layout touches (offsets from `this`, which has the vptr and CFeWidget header).
struct SLayout478
{
    char           hdr[0x0C];
    CFeSpriteDef  *spr[5];              // +0x0C
    unsigned char  played[5];           // +0x20 (+0x24 is the cue flag of element 4)
    char           pad25[3];
    CVec2          pos[2];              // +0x28 base position of elements 1 and 2
    CVec2          size[2];             // +0x38 base size of elements 1 and 2
    float          start[5];            // +0x48 when the element starts fading in
    float          end[5];              // +0x5C when it starts fading out (-1 = never)
    float          time;                // +0x70
};
typedef char CheckLayout478Time[offsetof(SLayout478, time) == 0x70 ? 1 : -1];

// FUNCTION: 0x000b9180 ?Layout@C_vt_003AB478@@QAEXXZ (NONMATCHING control flow, jump table, Play/_ftol2 calls, ebx=1 and the per-iteration sprite re-reads match; differs in XMM numbering (game loads 1.0 into XMM1 at the top and keeps inv in XMM2, ours XMM3/XMM1), frame 0xa8 vs 0x88 (game has more distinct CVec2 temp slots and separate ClampF slots) and the stack offsets that follow; tried: sprite cached in a local (worse, ebx lost), re-read v->spr[i] each use (best); permuter candidate)
// Animates the five elements (this=EDI): fades each in over its duration, runs the per-element effect
// (sound cue, pulse, alpha) and fades it out again once its end time has passed.
void C_vt_003AB478::Layout()
{
    SLayout478 *v = (SLayout478 *)this;
    for (int i = 0; i < 5; i++) {
        if (!v->spr[i])
            continue;
        if (v->start[i] > v->time)
            continue;
        g_feHeapLayers[kLayoutLayer[i] + m_layer].mode = 0;
        float t = ClampF((v->time - v->start[i]) / kLayoutFadeTime[i], 0.0f, 1.0f);
        CVec4 c = v->spr[i]->colour;
        float inv = 1.0f - t;
        c.w = 1.0f;
        if (i == 3)
            c.w = 1.0f - inv;
        v->spr[i]->colour = c;
        switch (i) {
        case 0:
        case 3:
            v->spr[i]->m_2C = g_fe_56FCA0 * inv;
            if (!v->played[i]) {
                g_sfx.Play(g_sfx.m_channelB, 0xB9A33E7654300000ui64, 0.7f, 1.0f, false, 0.0f);
                v->played[i] = 1;
            }
            break;
        case 1:
        case 2: {
            float s = (Sin((v->time - (v->start[i] + kLayoutFadeTime[i])) * 360.0f * 0.0174533f) * 0.05f + 1.0f) *
                          (1.0f - inv) + 0.001f;
            CVec2 ns(s * v->size[i - 1].x, s * v->size[i - 1].y);
            CVec2 d = ns - v->size[i - 1];
            CVec2 h = d * 0.5f;
            CVec2 p = v->pos[i - 1] - h;
            v->spr[i]->pos = p;
            v->spr[i]->size = ns;
            if (!v->played[i]) {
                g_sfx.Func_1423F0();
                v->played[i] = 1;
            }
            break;
        }
        case 4:
            if (!v->played[4]) {
                g_sfx.Func_142420();
                v->played[4] = 1;
            }
            *((unsigned char *)v->spr[i] + 0x37) = (unsigned char)(inv * 255.0f + 0.5f);
            break;
        }
        if (v->end[i] != -1.0f) {
            float end = v->end[i] + v->start[i];
            if (v->time > end) {
                float t2 = ClampF((v->time - end) * 2.0f, 0.0f, 1.0f);
                float inv2 = 1.0f - t2;
                if (inv2 == 0.0f) {
                    g_feHeapLayers[kLayoutLayer[i] + m_layer].mode = 1;
                } else {
                    CVec4 c2 = *(const CVec4 *)g_feCameraTarget;
                    c2.w = inv2;
                    v->spr[i]->colour = c2;
                }
            }
        }
    }
}
