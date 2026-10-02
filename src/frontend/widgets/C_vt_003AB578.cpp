// Front-end widget C_vt_003AB578 (config/tu_split.csv, 0xBEB10-0xC0xxx, g_widgetMgr+0x6428):
// two grid-cursor sprites that ease towards a size taken from the lobby state. (W4D)
// 0xBEB10 is not a member of the widget: it reads the lobby object at 0x5560F0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/maths.h"
#include "frontend/C_vt_003AB578.h"
#include "frontend/felobby.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"         // g_feScreenPhase

// FUNCTION: 0x000beb10
int CFeLobby::SlotIndex(int slot)
{
    if (m_state != 3 && m_state != 4) {
        CFeLobbyRow *e = (CFeLobbyRow *)((char *)this + slot * 12);
        int n = 0;
        if (e->player)
            n = e->player->count;
        return e->index % Max(n, 1);
    }
    return 0;
}

// FUNCTION: 0x000beb80
void C_vt_003AB578::Init()
{
    Register(3);
    m_cur[0] = 0.1f;
    m_target[0] = 0.1f;
    m_cur[1] = 0.1f;
    m_target[1] = 0.1f;
    m_a[0] = 0;
    m_sprites[0] = 0;
    m_b[0] = 0;
    m_a[1] = 0;
    m_sprites[1] = 0;
    m_b[1] = 0;
    g_feTune[0x58 / 4] = 0.481f;
    g_feTune[0x5C / 4] = 0.0f;
    g_feTune[0x60 / 4] = 0.789f;
    g_feTune[0x64 / 4] = 0.0f;
}

// FUNCTION: 0x000bf4c0
void C_vt_003AB578::RefreshTargets()
{
    int cur = g_feLobbyCursor;
    unsigned char flag;
    if (g_feLobby.m_234 == 4 && (g_feLobby.m_state == 3 || g_feLobby.m_state == 4))
        flag = g_feLobby.m_entries[g_feLobby.m_selected + 20].flag;
    else
        flag = g_feLobby.m_entries[g_feLobby.m_selected].flag;
    m_want = (flag == 0);
    if (cur > -1 && g_feLobbyBusy != 1) {
        m_target[0] = ClampF((g_feLobbyPairs[cur].y - 140.0f) * (1.0f / 65.0f), 0.1f, 1.0f);
        m_target[1] = ClampF((g_feLobbyPairs[cur].x - 500.0f) * 0.0005f, 0.1f, 1.0f);
    } else {
        m_target[0] = 0.1f;
        m_target[1] = 0.1f;
    }
}

// FUNCTION: 0x000bf5f0
void C_vt_003AB578::Update(float dt)
{
    if (m_target[0] > m_cur[0]) {
        m_cur[0] = dt * 3.0f + m_cur[0];
        if (m_cur[0] > m_target[0])
            m_cur[0] = m_target[0];
    } else if (m_cur[0] > m_target[0]) {
        m_cur[0] = m_cur[0] - dt * 3.0f;
        if (m_cur[0] < 0.1f)
            m_cur[0] = 0.1f;
    }
    if (m_target[1] > m_cur[1]) {
        m_cur[1] = dt * 3.0f + m_cur[1];
        if (m_cur[1] > m_target[1])
            m_cur[1] = m_target[1];
    } else if (m_cur[1] > m_target[1]) {
        m_cur[1] = m_cur[1] - dt * 3.0f;
        if (m_cur[1] < 0.1f)
            m_cur[1] = 0.1f;
    }
    for (int i = 0; i < 2; i++) {
        CFeSpriteDef *s = m_sprites[i];
        float v = (float)(int)((m_cur[i] + 0.0001f) * 10.0f) * 0.1f;
        CVec2 sz(g_feTune[0x00 / 4] * g_feTune[0x40 / 4] * v, g_feTune[0x04 / 4] * g_feTune[0x44 / 4]);
        CVec2 uv((g_feTune[0x28 / 4] - g_feTune[0x20 / 4]) * v + g_feTune[0x20 / 4], g_feTune[0x2C / 4]);
        s->size = sz;
        s = m_sprites[i];
        CVec2 *p = &s->invSize;
        p[0] = *(CVec2 *)&g_feTune[0x20 / 4];
        p[1] = uv;
    }
    if (g_feLobby.m_state == 0 && m_want != m_shown) {
        bool hide;
        if (!m_want || m_3e)
            hide = true;
        else
            hide = false;
        int mode = !hide;
        g_feHeapLayers[m_layer].mode = mode;
        g_feHeapLayers[m_layer + 1].mode = mode;
        g_feHeapLayers[m_layer + 2].mode = mode;
        m_shown = m_want;
    }
}

// FUNCTION: 0x000bf7f0
void C_vt_003AB578::Slot0(int arg)
{
    if (g_feScreenPhase == 2 || g_feScreenPhase == 3) {
        CVec2 p(g_feTune[0x48 / 4], (1.0f - g_fe_557A60) * g_feTune[0x54 / 4]);
        m_rootPos->pos = p;
    }
    RefreshTargets();
    Update(*(float *)&arg);
}

// FUNCTION: 0x000bf860 (NONMATCHING two register swaps in the tail of each inlined root-free (4 lines; ecx/edx order); tried: 4 spellings of the tail, shared list helper)
void C_vt_003AB578::Release()
{
    m_active = false;
    for (int i = 0; i < 2; i++) {
        if (m_b[i]) {
            g_feTexDict.Free(m_b[i], m_layer);
            m_b[i] = 0;
        }
        if (m_a[i]) {
            g_feTexDict.Free(m_a[i], m_layer + 1);
            m_a[i] = 0;
        }
        if (m_sprites[i]) {
            g_feTexDict.Free(m_sprites[i], m_layer + 2);
            m_sprites[i] = 0;
        }
    }
    g_feHeapLayers[m_layer].m_0C = 0;
    g_feHeapLayers[m_layer + 1].m_0C = 0;
    g_feHeapLayers[m_layer + 2].m_0C = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
    FeFreeRootSprite(m_rootPos);
    m_rootPos = 0;
}
