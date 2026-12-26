// Front-end screens (config/tu_split.csv tu 184, 0x72A30-0x72CC0: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/C_vt_003AB4C0.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "game/raceobj.h"
#include "core/textbank.h"
#include "core/conv.h"

// Slot 38 of the session's mode object (g_session + 0x1B8) read as a bool; the 38 dummies place it.
struct CModeBoolView38
{
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19(); virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24(); virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29(); virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34(); virtual void V35(); virtual void V36(); virtual void V37();
    virtual bool Slot38();
};

// Restarts the full-screen fader in `style` on its two heap layers (same block as C_vt_003AC06C.cpp). The
// original's helper held a 16-byte object the optimiser deleted: kept in a helper that calls nothing, the dead
// CVec4 realigns the caller (`and esp,-16`) without moving the callees' parameters (match_m22 / M32).
static __forceinline int FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();
    int layer = g_widgetMgr.m_w0000.m_layer;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    w->m_active = true;
    w->m_0B = false;
    w->m_style = style;
    w->m_64 = g_feFade.m_19fd;
    w->m_fade = -1.0f;
    w->m_fadeTime = -1.0f;
    w->m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    return layer;
}

// FUNCTION: 0x00072a30 Func_72A30 (matches with the ddc src/driver (esc239: the driver passes &g_screenMgr.m_s0D90 as the game's caller does, and escapes g_feFlag_55927D); earlier notes: esc188 276 -> 161: the Func_CA3A0 stand-in gave this=ECX (game EBX); two locals live across its clobbers now take ESI/EDI and `this` arrives in EBX, which brings back the game's split EBX zero web. Left: register homes after the session test (game `cmp al,bl`, a zero in EBX across the vcall). Earlier note, one attempt only: logic follows the disassembly, but the frame/register homes differ (game and esp,-16 with push ecx, ours and esp,-16 with EBX/EBP pushes and the session test first) and the 16-aligned callee stand-ins/Slot38 vcall are untuned; tried: single compile)
// Makes the results screen (g_screenMgr.m_s0D90) current (phase 2), opens the fader and the prompt
// widgets, shows the two-line caption for the local result and clears the row queue
// (layout: C_vt_003AC0A4.cpp CRowQueue).
// Enters the two-player-aware frontend screen: resets fade/state, starts the fader, sets the title text and clears the per-player rows.
bool __stdcall Func_72A30(void *screen)
{
    char *screenBytes = (char *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    screenBytes[0x178] = g_session && (void *)g_session == (void *)&g_game.crashSetup2P;

    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    int layer = FeFaderBegin(&fader, 8);
    (void)layer;
    if (fader.m_64) {
        fader.Start(0);
        fader.Update();
    }
    g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
    g_widgetMgr.m_w0A7C.Refresh();

    int textOffset;
    CModeBoolView38 *mode;
    bool hasMode = false;
    if (g_session && (mode = *(CModeBoolView38 **)((char *)g_session + 0x1B8)) != 0)
        hasMode = mode->Slot38();
    if (hasMode)
        textOffset = *(unsigned char *)((char *)&g_game + 0x2E181);
    else
        textOffset = 0;
    if (screenBytes[0x178]) {
        textOffset *= 2;
        g_widgetMgr.m_w0D08.Func_CA3A0(g_textBank->strings[0x2F4 + textOffset], g_textBank->strings[0x2F5 + textOffset]);
    } else
        g_widgetMgr.m_w0D08.Func_CA3A0(g_textBank->strings[0x2F4 + textOffset], 0);

    *(float *)(screenBytes + 0x170) = -1.0f;
    screenBytes[0x176] = 0;
    screenBytes[0x177] = 0;
    screenBytes[0x179] = 0;
    int *row = (int *)(screenBytes + 0x78);
    int *pos = (int *)(screenBytes + 0x168);
    for (int player = 2; player != 0; player--) {
        pos[-2] = 0;
        pos[0] = 0;
        int *cells = row;
        for (int j = 0; j < 29; j++)
            cells[j] = 0;
        pos++;
        row += 29;
    }
    int *kind = (int *)(screenBytes + 4);
    for (int j = 0; j < 29; j++)
        kind[j] = 0x15;
    screenBytes[0x175] = 0;
    screenBytes[0x174] = 0;
    return true;
}
