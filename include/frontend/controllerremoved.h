// Widget CB3ControllerRemovedComponent (g_widgetMgr+0x5E20, size 0x258): the message for an unplugged
// controller. The screen goes dark and, for each of the two local players without a controller, a text on a black
// field names it.
#ifndef FRONTEND_CONTROLLERREMOVED_H
#define FRONTEND_CONTROLLERREMOVED_H

#include "frontend/feheap.h"
#include "frontend/scrollbar.h"         // CFeSprite

class CB3ControllerRemovedComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xC2DF0 (this=ECX, ret 4)
    void Release();                     // 0x20CD0 (the shared empty slot)

    void Init();                        // 0xC2D90 (this=EAX): registers the widget (2 layers), no message is shown yet
    void Reset();                       // 0xC2ED0 (this on the stack, ret 4): frees everything
    void CreateEntry(unsigned char slot, char pad);   // 0xC2FC0 (this=EBX, both on the stack, ret 8)
    void FreeEntry(unsigned char slot);           // 0xC3260 (this=ESI, slot=EBX)
    void MakeBackdrop();                // 0xC32A0 (this=ESI)

    CFeSprite *m_backdrop;              // +0x0C
    CFeSprite *m_textBackground[2];              // +0x10 (layer + 1) the black fields
    CFeSprite *m_label[2];              // +0x18 (layer + 1) the texts on them
    char       m_pad20[0x50 - 0x20];       // the text settings of the two messages (CreateEntry's SBadgeView)
    unsigned short m_texts[2][0x80];    // +0x50
    bool       m_disabled;              // +0x250 no message is shown; no code sets it
    char       m_pad251[7];
};

typedef char CheckSize_CB3ControllerRemovedComponent[sizeof(CB3ControllerRemovedComponent) == 0x258 ? 1 : -1];

#endif
