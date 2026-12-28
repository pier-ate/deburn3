// Letterbox widget (vtable 0x3AB374), src/hud/letterbox.cpp. One static instance at
// 0x3FF2C8. Two black bars slide in from the top and bottom of the view (the cinematic bars shown
// during a takedown or a crash), each with a thin glowing edge line, and the name of a signature
// takedown stands above the bottom bar.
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
    // 0x00050A70: this and mode on the stack (ret 8). The mode is the HUD state: 3 (a takedown) shows textured bars
    // and the text; the others show plain black rectangles and no text.
    void Rebuild(int mode);

    CHudSprite    *m_topBar;            // 0x20
    CHudSprite    *m_topLine;           // 0x24 (a CFeBarSprite)
    CHudSprite    *m_bottomBar;         // 0x28
    CHudSprite    *m_bottomLine;        // 0x2C (a CFeBarSprite)
    int            pad30;               // 0x30 (never written)
    CHudSprite    *m_prompt;            // 0x34
    CRaceProgress *m_progress;          // 0x38 racer's progress record: the prompt names its last signature takedown
};

// The texture drawn on the bars (0x00464658) and the unit UV rectangle (0x0056FD98 / 0x0056FDA0).
#include "frontend/fetextures.h"            // g_backdropTexture (0x00464658), an element of g_feSharedIconTextures
// Next, a constant of frontend/widgets/background.cpp.
#include "render/texrect.h"
extern const CTexRect kTitleRect;           // 0x0056FD98
// Text ids of the signature takedowns, indexed by CScoreCombo::m_signature (0x0039E978).
extern const int g_signatureTextIds[];

#endif
