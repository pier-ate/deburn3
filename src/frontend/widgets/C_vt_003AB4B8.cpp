// Front-end widget C_vt_003AB4B8 (config/tu_split.csv, 0xC2D90-0xC33xx, g_widgetMgr+0x5E20):
// the split-screen player badges. 0xC2FC0 (CreateEntry) is not decompiled yet. (W4D)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "core/conv.h"

// FUNCTION: 0x000c2d90
// Registers the widget (2 layers) and clears the two badge slots; the filler strings at +0x50 and
// +0x150 are emptied too.
void C_vt_003AB4B8::Init()
{
    Register(2);
    m_backdrop = 0;
    m_disabled = false;
    for (char i = 0; i < 2; i++) {
        m_label[i] = 0;
        m_frame[i] = 0;
        Raw<unsigned short>(0x50 + i * 0x100) = 0;
    }
}

// FUNCTION: 0x000c2df0 (NONMATCHING 0x2c bytes shorter; the game keeps the slot counter/car in stack slots and calls 0x17750 with EDX; callees unmatched conventions; tried: 1 form)
// Slot 0: create or free the badge of each local player as their controller goes away or comes
// back; nothing is shown while every active pad is connected.
void C_vt_003AB4B8::Slot0(int arg)
{
    if (!m_disabled && !g_race.input.ActivePadsConnected()) {
        if (!m_backdrop)
            MakeBackdrop();
        for (char i = 0; i < 2; i++) {
            char pad = g_race.input.padOfPlayer[i];
            if (g_race.input.m_b3b[i] && pad != -1) {
                bool unplugged = g_race.input.pads[pad].device->port == -1;
                if (!m_label[i]) {
                    if (unplugged)
                        CreateEntry(i, pad);
                } else if (!unplugged) {
                    FreeEntry(i);
                }
            }
        }
        return;
    }
    Reset();
}

// FUNCTION: 0x000c2ed0 (NONMATCHING the game frees the two entry pairs with one shared (layer+1)*16 and out-of-line Free for the backdrop; mine inlines 0x82 bytes more; tried: 1 form)
void C_vt_003AB4B8::Reset()
{
    CONV_STACK_THIS();
    m_active = false;
    if (m_backdrop) {
        g_feTexDict.Free(m_backdrop, m_layer);
        m_backdrop = 0;
    }
    for (int i = 0; i < 2; i++) {
        if (m_label[i]) {
            g_feTexDict.FreeInline(m_label[i], m_layer + 1);
            m_label[i] = 0;
            g_feTexDict.FreeInline(m_frame[i], m_layer + 1);
            m_frame[i] = 0;
        }
    }
}

// FUNCTION: 0x000c3260 (NONMATCHING slot arrives in EBX (byte) and Free is out-of-line in the game; mine takes it on the stack; tried: 1 form)
void C_vt_003AB4B8::FreeEntry(unsigned char slot)
{
    if (m_label[slot]) {
        g_feTexDict.Free(m_label[slot], m_layer + 1);
        m_label[slot] = 0;
        g_feTexDict.Free(m_frame[slot], m_layer + 1);
        m_frame[slot] = 0;
    }
}

// FUNCTION: 0x000c32a0 (NONMATCHING one byte; CVec2 temporaries copied in a different order; tried: 1 form)
// A half-transparent black rectangle over the whole screen.
void C_vt_003AB4B8::MakeBackdrop()
{
    CFeSprite *s = (CFeSprite *)g_feTexDict.Alloc(m_layer, g_feTextureId);
    CVec4 black;
    black.x = 0.0f;
    black.y = 0.0f;
    black.z = 0.0f;
    black.w = 0.5f;
    m_backdrop = s;
    s->Place(CVec2(0.0f, 0.0f), CVec2(0.0f, 0.0f), CVec2(640.0f, 480.0f), black, Draw2DSprite);
}
