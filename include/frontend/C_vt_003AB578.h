// Widget C_vt_003AB578 (g_widgetMgr+0x6428, size 0x40): two sprites (the lobby's grid cursors)
// whose size and texture window ease towards a target that comes from the lobby state. (W4D)
#ifndef FRONTEND_C_VT_003AB578_H
#define FRONTEND_C_VT_003AB578_H

#include "core/inobject.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef
#include "core/vec2.h"

class C_vt_003AB578 : public CFeWidget
{
public:
    void Slot0(int arg);                // 0xBF7F0 (the arg is a float frame time)
    void Release();

    void Init();                        // 0xBEB80 (this=EAX)
    void RefreshTargets();              // 0xBF4C0 (this=EDX)
    void Update(float dt);              // 0xBF5F0 (this=ECX, ret 4)
    // 0xBEC10 (mvploop11 added; placeholder name, not decompiled): opens the widget (allocates its
    // sprites); this=ESI, b on the stack (ret 4). Called by OpenCarShow 0x717B0.
    bool Open(bool b);                  // 0xBEC10 (returns true in AL; OpenCarShow ignores it)

    CFeSpriteDef *m_a[2];               // +0x0C (layer + 1)
    CFeSpriteDef *m_sprites[2];         // +0x14 (layer + 2)
    CFeSpriteDef *m_b[2];               // +0x1C (layer)
    float         m_cur[2];             // +0x24 eased values
    float         m_target[2];          // +0x2C targets
    CFeSpriteDef *m_rootPos;            // +0x34 root node (its position follows the lobby)
    CFeSpriteDef *m_root;               // +0x38 root node
    bool          m_want;               // +0x3C
    bool          m_shown;              // +0x3D
    bool          m_3e;                 // +0x3E
    char          m_3f;
};

// Tuning values of this widget and its siblings (.data 0x406A30..0x406A88).
extern struct SVec2Init g_carCursorArrowSizeData;  // 0x00406A30
#define g_feTune IN_OBJECT(g_carCursorArrowSizeData, 0, float (*)[])  // 0x00406A30

#endif
