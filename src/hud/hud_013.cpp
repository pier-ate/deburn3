// HUD TU 107 (provisional; config/tu_split.csv, 0x58AD0-0x59850, .CRT$XCU seg 101). Only the
// speed accessor at its end is decompiled; the widget at 0x58AD0-0x59837 (Init, Update, a 2.2 KB
// Refresh) is not attempted yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/racestate.h"
#include "hud/hud013widget.h"
#include "core/textbank.h"
#include <float.h>

// TU-local constants (.CRT$XCU 0x267EA0 / 0x267EC0; the names carry the .bss address 0x54fcXX).
static float kHud013_8c = 168.0f;
static float kHud013_90 = 27.0f;

// FUNCTION: 0x00059840
float CPlayerCar::GetSpeed() const
{
    return speed;
}

// 0x00058F80 (not decompiled): ret 4, the widget on the stack.
void __stdcall Func_58F80(CHudWidget3AB3C8 *w);

// FUNCTION: 0x00058ad0 ?Init@CHudWidget3AB3C8@@QAEXXZ (NONMATCHING written from the disassembly; 272 diff lines from register homes: the game spills the view pointer to [esp+0x14] (ours keeps it in EBX), uses BL as the loop-1 flag temp, keeps n in EDI/EBX differently and has a 0x68 frame (ours 0x78: one extra CVec4 slot); inlined CFeTexDict::Alloc (harness: inline copy + pointer pin) matches in shape; tried: bool temp for racer flag, CVec4 t temp vs direct)
void CHudWidget3AB3C8::Init()
{
    CHudView *view = &m_owner->players[m_player].view;
    m_ready = true;
    int n = 1;
    for (int r = 0; r < g_raceState.numRacers; r++) {
        bool done = g_raceState.racers[r]->progress.finished;
        if (!done)
            n += 2;
    }
    CHudWidget::Init(2, 0, n, 1, m_anchor0, m_flags0);
    m_poolNext = m_poolId + 1;
    m_poolBase = m_poolId;
    int i;
    for (i = 0; i < n; i++)
        m_sprites[i] = view->AllocSprite(m_poolNext, m_root);
    for (; i < 12; i++)
        m_sprites[i] = 0;
    m_50[0] = 0;
    m_50[1] = 0;
    m_50[2] = 0;
    m_50[3] = 0;
    m_50[4] = 0;
    int j = 0;
    for (i = 0; i < g_raceState.numRacers; i++) {
        if (g_raceState.racers[i]->progress.finished)
            continue;
        CHudSprite *s = view->AllocSprite(m_poolBase, m_root);
        CVec2 size(210.0f, 24.0f);
        m_bars[j] = s;
        s->u = 0.0f;
        s->v = 19.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f) * (24.0f / 210.0f);
        float y = (float)j * kHud013_90 + 120.0f;
        s->pos = CVec2(-30.0f, y) - size * CVec2(0.0f, 0.0f);
        s->size = size;
        s->colour = g_hudBarColour;
        s->draw = HudDrawBar;
        j++;
    }
    CHudSprite *s = view->AllocSprite(m_poolBase, m_root);
    CVec2 size(210.0f, 27.0f);
    m_bars[i] = s;
    s->u = 0.0f;
    s->v = 19.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f) * (27.0f / 210.0f);
    s->pos = CVec2(-30.0f, 0.0f) - size * CVec2(0.0f, 0.0f);
    s->size = size;
    s->colour = g_hudBarColour;
    s->draw = HudDrawBar;
    CVec4 colA, colB;
    int id;
    if (g_raceState.racerPool[0].progress.finished) {
        colA = g_hudColourHi;
        colB = g_hudColourMid;
        id = 0x89c;
    } else {
        colA = g_hudWhite;
        CVec4 t;
        t.x = 0.2f;
        t.y = 0.4f;
        t.z = 0.6f;
        t.w = 1.0f;
        colB = t;
        id = 0x89b;
    }
    const unsigned short *text = g_textBank->strings[id];
    CVec2 pivot(0.0f, 0.0f);
    CVec2 pos(0.0f, 0.0f);
    m_sprites[n - 1]->SetText(&pos, &colA, &colB, 40.0f, 1.0f, 0x21, FLT_MAX, &pivot, text);
    Func_58F80(this);
}


// FUNCTION: 0x00058f70 ?Update@CHudWidget3AB3C8@@
// Slot 0 forwards `this` to 0x58F80 as a tail call (dt is unused).
void CHudWidget3AB3C8::Update(float dt)
{
    Func_58F80(this);
}
