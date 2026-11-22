// Front-end screen C_vt_003AC014 (config/tu_split.csv tu 199, 0x778D0-0x77DC0, .CRT$XCU segment 191:
// headers H1 H2 H3 H5 H4 H6). Not yet decompiled here: Activate (0x778D0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/rdataconst.h"            // g_k3A69B4 g_k3A5600
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/flow.h"
#include "game/eventrequest.h"
#include "game/raceobj.h"
#include "core/conv.h"
#include "frontend/randomunlock.h"      // g_feRandom
#include "frontend/feheap.h"
#include "frontend/fecommon.h"
#include "frontend/C_vt_003AB5D8.h"
#include "core/textbank.h"
#include "app/racetask.h"
#include <string.h>
#include <stdlib.h>

void __stdcall RenderLoadingFrame(float t);         // 0x0002F650 (radialblur.cpp; ret 4)
void Func_77BC0();                                  // 0x00077BC0

extern CVec4  g_feListColour;                       // 0x00557980 (placeholder name)
extern float  g_fe_56FDE8;                          // 0x0056FDE8 (the screen height static, placeholder name)

// Gives the caller its `and esp,-16` frame without a 16-byte object in the caller's own body (conv.h
// CONV_ALIGN16_OBJ; R11 / esc43). esc684: with a `CVec4 dead` and CVec2 rectangle locals in Activate itself,
// Func_CB5F0 0xCB5F0 lost its this=EBX in the whole program (Activate is one of its two callers; the other,
// C_vt_003AC06C::Show 0x86F70, already had this form). The rectangle is three plain float pairs for the
// same reason.
static __forceinline void FeAlign16Frame()
{
    CONV_ALIGN16_OBJ();
}

// FUNCTION: 0x000778d0 ?Activate@C_vt_003AC014@@QAE_NXZ (NONMATCHING esc684: 122 unchanged in the harness with the 16-aligned frame from FeAlign16Frame and float-pair rectangles (the whole-program form, see above); the game keeps zero in EBX (xor ebx,ebx at entry, bl stores, push ebx) and loads g_feTextureId (ESI) / g_feHeapLayers (EDI) up front; ours puts `true` in EBX and loads them later; frame is and esp,-16 but sub 0x18 vs 0x24; same cause as Func_77BC0; tried: return in case 0, texId/layers locals, zero local, dead CVec4. esc394 (122, frame now 0x24 as the game): the convention verdict flags Func_CB5F0 0xCB5F0 (game this=EBX, ours ESI): ours keeps `true` in EBX live to the final `mov al,bl`, so EBX is not free for the callee's `this`; the game's EBX is the zero, dead after `push ebx`; the C_vt_003AC06C.drv.cpp stand-in shape (16-aligned array, two values across the clobbers) left it at ESI; the game also reloads g_feTexDict.m_layers for the second mode store (no `layers` local) but loads it up front in case 1; w59a probes (build/agent_w59a/q4.cpp, same structure compiled alone): the `mov ebx,1` is a constant-1 web that wins EBX against the zero web as soon as one arm has >= 3 byte stores of 1 (case 1: [55927D], m_active, m_64) plus `return true`; with only 2 of the 3 constant (a probe with one store from a variable) or 4 zero byte stores in the entry block the zero web forms (xor ebx,ebx, bl stores); the game has all 3 one-stores and still the zero web, so its zero count or the one-stores' blocks differ in a way the source does not show yet)
// Becomes the current screen and sets up the loading overlay for the front-end's load mode
// (g_fe_463AF0): 0 only picks the race music, 1/3 show the fader with a backdrop, 2 also arms the
// car-slot wait.
bool C_vt_003AC014::Activate()
{
    CONV_STACK_THIS();
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = this;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    FeAlign16Frame();
    CB3BackgroundComponent *w = &g_widgetMgr.m_w0000;
    switch (g_fe_463AF0) {
    case 0:
        g_raceMusicId = 0x94413FA75E03E9D1ui64;
        break;
    case 1:
    case 3: {
        int layer = g_widgetMgr.m_w0000.m_layer;
        int lo = g_widgetMgr.m_w0000.m_layer + 1;
        int hi = g_widgetMgr.m_w0000.m_layer + 2;
        int texId = g_feTexDict.m_textureId;
        CFeHeapLayer *layers = g_feTexDict.m_layers;
        g_feFlag_55927D = true;
        w->m_active = true;
        w->m_0B = false;
        w->m_style = 6;
        w->m_64 = true;
        w->m_fade = -1.0f;
        w->m_fadeTime = -1.0f;
        w->m_68 = false;
        layers[hi].mode = 0x10;
        layers[lo].mode = 8;
        CFeSpriteDef *spr = g_feTexDict.Alloc(texId, layer);
        float size[2] = { g_fe_56FD58, g_fe_56FDE8 };
        float pivot[2] = { 0.0f, 0.0f };
        float anchor[2] = { 0.0f, 0.0f };
        w->m_handle = (int)spr;
        spr->SetupRect((CVec2 *)anchor, (CVec2 *)pivot, (CVec2 *)size, &g_feListColour);
        g_widgetMgr.m_w0F08.Func_CB5F0(0);
        break;
    }
    case 2: {
        int layer = g_widgetMgr.m_w0000.m_layer;
        int lo = g_widgetMgr.m_w0000.m_layer + 1;
        int hi = g_widgetMgr.m_w0000.m_layer + 2;
        int texId = g_feTexDict.m_textureId;
        CFeHeapLayer *layers = g_feTexDict.m_layers;
        w->m_64 = g_feFlag_55927D;
        g_feFlag_55927C = true;
        w->m_active = true;
        w->m_0B = false;
        w->m_style = 6;
        w->m_fade = -1.0f;
        w->m_fadeTime = -1.0f;
        w->m_68 = false;
        layers[hi].mode = 0x10;
        layers[lo].mode = 8;
        CFeSpriteDef *spr = g_feTexDict.Alloc(texId, layer);
        float size[2] = { g_fe_56FD58, g_fe_56FDE8 };
        float pivot[2] = { 0.0f, 0.0f };
        float anchor[2] = { 0.0f, 0.0f };
        w->m_handle = (int)spr;
        spr->SetupRect((CVec2 *)anchor, (CVec2 *)pivot, (CVec2 *)size, &g_feListColour);
        g_widgetMgr.m_w0F08.Func_CB5F0(1);
        break;
    }
    }
    return true;
}

// FUNCTION: 0x00077b20
// Per-frame update: applies waiting car slots, draws the loading frame, frees the entry widget.
void C_vt_003AC014::Slot0()
{
    CONV_STACK_THIS();
    if (g_feFlag_55927C) {
        if (g_carSlots.Func_62EE0()) {
            g_feFlag_55927C = false;
            Func_77BC0();
        }
    }
    if (g_fe_463AF0 == 0) {
        int count = *(int *)((char *)&g_game + 0x2D0A0);
        float f = (float)count * 0.142857149f;
        f = f * g_k3A69B4;
        f = f + g_k3A5600;
        if (f > 1.0f)
            f = 1.0f;
        RenderLoadingFrame(f);
    }
    if (g_widgetMgr.m_w5E20.m_active)
        g_widgetMgr.m_w5E20.Reset();
}

// 0xEDDC0 (widgets_011 range, not decompiled): sets the car-select row widget's detail from (kind, textId).
bool __stdcall Func_EDDC0(C_vt_003AB548 *w, int kind, int textId);

// Text ids by the number after "CARS" / the other prefixes in the loaded car's name (.rdata 0x38FBFC, 0x38FC1C).
static const int kTextIdsA[8] = { 0x44160000, 0x8CE, 0x8CF, 0x8CD, 0x8D0, 0x8D1, 0x8D3, 0x8D2 };
static const int kTextIdsCars[13] = { 0x8D4, 0x94C, 0x958, 0x95B, 0x937, 0x93A, 0x946, 0x940, 0x92E,
                                      0x931, 0x943, 0x925, 0x928 };

// FUNCTION: 0x00077bc0
// esc113: matched with the fader block in the esc112 form (layer, layer+1, layer+2 each read through
// g_widgetMgr.m_w0000, in that order, 36 -> 23), m_textureId read before them (23 -> 6) and m_handle stored
// before the pos vector is built (6 -> 0).
// Starts the loading overlay: shows the fader with the loaded car's image and its hint text.
void Func_77BC0()
{
    int kind = 0;
    CB3BackgroundComponent *w = &g_widgetMgr.m_w0000;
    w->m_active = false;
    w->Close();
    int root = g_feTexDict.m_textureId;
    int layer = g_widgetMgr.m_w0000.m_layer;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    w->m_64 = g_feFlag_55927D;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = 5;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_feTexDict.m_layers[hi].mode = 0x10;
    g_feTexDict.m_layers[lo].mode = 8;
    CFeSprite *spr = (CFeSprite *)g_feTexDict.Alloc(root, layer);
    CVec4 tint;                         // dead: only gives the game's 16-aligned frame
    tint = *(const CVec4 *)g_feCameraTarget;
    CVec2 size(g_fe_56FD58, 384.0f);
    CVec2 pivot(0.0f, 0.0f);
    w->m_handle = (int)spr;
    CVec2 pos(0.0f, 64.0f);
    spr->SetImage(&pos, &pivot, &size, (const CVec4 *)g_feCameraTarget, (CTexture *)g_carSlots.m_image,
                  &g_feIconUVs[0].uv0, &g_feIconUVs[0].uv1, 0);
    w->FadeTo(-1.0f);
    w->Func_BA1C0(-1.0f);
    const char *name = (const char *)g_carSlots.m_image + 0x48;
    int textId, arg;
    if (strncmp(name, "GNRL", 4) == 0) {
        if (g_feRandom.Int() & 1) {
            arg = textId = 0x903;
            kind = 1;
        } else {
            arg = textId = 0x8D5;
        }
    } else {
        if (strncmp(name, "CARS", 4) == 0) {
            textId = 0x8CC;
            arg = kTextIdsCars[atol(name + 4)];
            kind = 3;
        } else {
            textId = 0x8CC;
            arg = kTextIdsA[atol(name + 4)];
            kind = 2;
        }
    }
    g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[textId]);
    Func_EDDC0(&g_widgetMgr.m_w4AA0, kind, arg);
}
