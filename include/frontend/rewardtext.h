// Widget CB3AwardTextComponent (g_widgetMgr+0x6868, size 0x88): the text over the reward movies, "CONGRATULATIONS" and
// what was won.
#ifndef FRONTEND_REWARDTEXT_H
#define FRONTEND_REWARDTEXT_H

#include "frontend/feheap.h"
#include "core/vec2.h"

class CB3AwardTextComponent : public CFeWidget
{
public:
    void UpdateFrame(int arg);                // 0xB89E0 (arg is really the float frame time)
    void Release();                     // 0xB8A10
    void Layout();                      // 0xB9180 (this=EDI)
    void Init();                        // 0xB95B0 (this=EAX): really the Init of the background, see rewardtext.cpp
    bool Setup(int mode, int arg);      // 0xB8850 (this=EAX, mode=ECX, arg=EDX)
    void BuildTexts();                  // 0xB8BC0 (this=EAX)

    // The five texts: 0 "CONGRATULATIONS", 1 and 2 the lines, 3 "UNLOCKED!", 4 the car's name.
    struct CFeSpriteDef *m_sprites[5];  // +0x0C
    bool  m_played[5];                  // +0x20 the text's sound has been played
    char  m_pad25[3];
    CVec2 m_linePosition[2];            // +0x28 of texts 1 and 2 at their normal size
    CVec2 m_lineSize[2];                // +0x38
    float m_startTime[5];               // +0x48 when each text appears
    float m_stayTime[5];                // +0x5C how long each stays (-1 = for good)
    float m_time;                       // +0x70
    float m_length;                     // +0x74 of the whole, 9 s for a car and 1 s otherwise
    int   m_which;                      // +0x78 which car, tour or lap; of a special event its region
    int   m_mode;                       // +0x7C the kind of reward (CB3MoviePage::KIND_)
    char  m_pad80[0x88 - 0x80];
};
typedef char CheckSize_CB3AwardTextComponent[sizeof(CB3AwardTextComponent) == 0x88 ? 1 : -1];

#endif
