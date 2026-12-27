// CB3ChatDisplayComponent: the chat lines of the online lobby (g_widgetMgr+0x4160, size 0x870).
#ifndef FRONTEND_CHATDISPLAY_H
#define FRONTEND_CHATDISPLAY_H

#include "frontend/feheap.h"
#include "frontend/feicons.h"           // CFeSpriteDef

class CB3ChatDisplayComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0x249B0 (shared, an empty `ret 4`)
    void Release();                     // 0xC1E60
    void SetOrientation(int style);         // 0xC1630 (this=EDI, style=EAX)
    void Prepare(int mode);          // 0xC1970 (this=EAX, mode on the stack, ret 4)
    bool PrepareWithoutStrings(int mode);          // 0xC1BD0 (this=EAX, mode on the stack, ret 4; returns true)
    void AddNewMessage(const unsigned short *text, const char *tag);   // 0xC1ED0 (this and tag on the stack, text=EDX, ret 8)
    void CheckTextLengths(int rows);          // 0xC21F0 (rows=EAX, this on the stack, ret 4): wraps the text rows wider than the box

    char          m_0C[0x860 - 0x0C];
    CFeSpriteDef *m_tableSprite;                // +0x860 on layer m_layer + 1
    CFeSpriteDef *m_panel;                // +0x864 on layer m_layer
    CFeSpriteDef *m_root;               // +0x868 root/clip node (layer m_layer + 1's m_0C)
    char          m_86C[4];
};

#endif
