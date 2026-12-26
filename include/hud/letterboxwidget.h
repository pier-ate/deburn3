// Letterbox widget (vtable 0x3AB374, V077), src/hud/C_vt_003AB374.cpp. One static instance at
// 0x3FF2C8. Two black bars slide in from the top and bottom of the view (the cinematic bars shown
// over a racer's takedown/crash message), each with a thin glowing edge line, and a text prompt
// sprite sits above the bottom bar. Names are placeholders; the shape is read from the code.
#ifndef HUD_LETTERBOXWIDGET_H
#define HUD_LETTERBOXWIDGET_H

#include "hud/hudwidget.h"
#include "frontend/febar.h"

class CLetterboxWidget : public CB3HUDComponent
{
public:
    virtual void UpdateTransition(float t, bool fadeIn, int state, int prevState);   // 0x00050F60 (this=ECX, ret 0x10)

    // 0x000509B0: this=ESI, flags=EAX, anchor=ECX, player on the stack (ret 4).
    bool Init(int player, int anchor, int flags);
    // 0x00050A70: this and mode on the stack (ret 8). Mode 3 shows textured bars and the message
    // prompt; other modes show plain black rectangles and no prompt.
    void Rebuild(int mode);

    CHudSprite    *m_topBar;            // 0x20
    CHudSprite    *m_topLine;           // 0x24 (a CFeBarSprite)
    CHudSprite    *m_bottomBar;         // 0x28
    CHudSprite    *m_bottomLine;        // 0x2C (a CFeBarSprite)
    int            pad30;               // 0x30 (never written)
    CHudSprite    *m_prompt;            // 0x34
    CRaceProgress *m_progress;          // 0x38 racer's progress record (message id at +0x250)
};

// CRaceProgress +0x250: message id shown in the prompt, -1 for none (MERGE ITEM: game/racers.h
// has it in pad124).
inline int RaceMessageId(const CRaceProgress *p) { return *(const int *)((const char *)p + 0x250); }

// CB3HUDManager+0xE0: a flag byte the letterbox sets (and hud_009's CB3HUDManager code clears). It is hudwidget.h's
// CB3HUDManager::padE0, reached through this accessor (MERGE ITEM: a real bool member).
inline bool &HudLetterboxFlag(CB3HUDManager *hud) { return *(bool *)((char *)hud + 0xE0); }

// The texture drawn on the bars (0x00464658) and the unit UV rectangle (0x0056FD98 / 0x0056FDA0).
// esc389: this was `g_hudBarTexture`, which hudbar.h declares for 0x0046093C ("hud_element01"): one name for two
// objects. The front end's widgets name 0x464658 g_feTexture464658 too (C_vt_003AB4F0.cpp, C_vt_003AB4D0.cpp).
#include "frontend/fetextures.h"            // g_feTexture464658 (0x00464658), an element of g_feArrowTexture
// q3x: one object of four floats (0x2A26F0 stores all of it), as C_vt_003AB4F0.cpp reads it.
extern float     g_fe56FD98[4];             // 0x0056FD98
#define g_uvTopLeft     (*(CVec2 *)&g_fe56FD98[0])
#define g_uvBottomRight (*(CVec2 *)&g_fe56FD98[2])
// Text ids of the racer messages, indexed by CRaceProgress::message ids (0x0039E978).
extern const int g_messageTextIds[];

#endif
