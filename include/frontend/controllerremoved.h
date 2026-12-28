// Widget CB3ControllerRemovedComponent (g_widgetMgr+0x5E20, size 0x258): the split-screen player badges. A dim
// backdrop and, for each of the two local players whose controller has been unplugged, a pair of
// sprites (frame and name text).
#ifndef FRONTEND_CONTROLLERREMOVED_H
#define FRONTEND_CONTROLLERREMOVED_H

#include "frontend/feheap.h"
#include "frontend/scrollbar.h"         // CFeSprite

class CB3ControllerRemovedComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xC2DF0 (this=ECX, ret 4)
    void Release();                     // 0x20CD0 (the shared empty slot)

    void Init();                        // 0xC2D90 (this=EAX): registers the widget (2 layers), clears the badge slots
    void Reset();                       // 0xC2ED0 (this on the stack, ret 4): frees everything
    void CreateEntry(unsigned char slot, char car);    // 0xC2FC0 (this=EBX, both on the stack, ret 8)
    void FreeEntry(unsigned char slot);           // 0xC3260 (this=ESI, slot=EBX)
    void MakeBackdrop();                // 0xC32A0 (this=ESI)

    CFeSprite *m_backdrop;              // +0x0C
    CFeSprite *m_frame[2];              // +0x10 (layer + 1)
    CFeSprite *m_label[2];              // +0x18 (layer + 1)
    char       m_pad20[0x50 - 0x20];       // the text settings of the two messages (CreateEntry's SBadgeView)
    unsigned short m_texts[2][0x80];    // +0x50
    bool       m_disabled;              // +0x250
    char       m_pad251[7];
};

typedef char CheckSize_CB3ControllerRemovedComponent[sizeof(CB3ControllerRemovedComponent) == 0x258 ? 1 : -1];

#endif
