// Widget CB3EventFinishedComponent (g_widgetMgr+0x0A60, size 0x1C): the large heading on the first screen
// after the finish line, with a smaller line below it.
#ifndef FRONTEND_RESULTHEADING_H
#define FRONTEND_RESULTHEADING_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class CB3EventFinishedComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xC43C0 (update; arg = the frame time)
    void Release();                     // 0xC45D0

    void Animate(int dt);               // 0xC4450 (this=EAX, dt on the stack, ret 4)
    bool Prepare();                  // 0xC4170 (this=ESI): set-up

    CFeSpriteDef *m_headingText;            // +0x0C the heading, or 0
    CFeSpriteDef *m_captionText;            // +0x10 the line below it, or 0
    CFeSpriteDef *m_root;               // +0x14 root node (freed with FeFreeRootSprite)
    float         m_time;               // +0x18
};

#endif
