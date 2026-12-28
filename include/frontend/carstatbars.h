// Widget CB3CarStatsComponent (g_widgetMgr+0x6428, size 0x40): the two bars under the car on SELECT CAR, TOP SPEED and
// WEIGHT. Their size and texture window ease towards the values of the car that is shown.
#ifndef FRONTEND_CARSTATBARS_H
#define FRONTEND_CARSTATBARS_H

#include "core/inobject.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "core/vec2.h"

class CB3CarStatsComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xBF7F0 (the arg is a float frame time)
    void Release();

    void Init();                        // 0xBEB80 (this=EAX)
    void RefreshTargets();              // 0xBF4C0 (this=EDX)
    void Update(float dt);              // 0xBF5F0 (this=ECX, ret 4)
    // 0xBEC10: opens the widget (allocates its
    // sprites); this=ESI, showLocked on the stack (ret 4). Called by OpenCarShow 0x717B0.
    bool Open(bool showLocked);         // returns true

    CFeSpriteDef *m_darkArrows[2];      // +0x0C (layer + 1) the whole bars
    CFeSpriteDef *m_whiteArrows[2];         // +0x14 (layer + 2) the white arrows over them, cut off at the value
    CFeSpriteDef *m_labels[2];               // +0x1C (layer)
    float         m_cur[2];             // +0x24 eased values
    float         m_target[2];          // +0x2C targets
    CFeSpriteDef *m_rootPos;            // +0x34 the node the sprites hang on, which slides
    CFeSpriteDef *m_root;               // +0x38 root node, cuts the sprites off
    bool          m_wantHidden;         // +0x3C the car on show is locked
    bool          m_isHidden;           // +0x3D the m_wantHidden that the layers were set for
    bool          m_showLocked;         // +0x3E never hide them
    char          m_pad3F;
};

#endif
