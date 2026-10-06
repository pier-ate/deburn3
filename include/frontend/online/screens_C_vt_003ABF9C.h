// The online settings / profile-entry screen C_vt_003ABF9C (src/frontend/online/C_vt_003ABF9C.cpp,
// 0xB0460-0xB2520). Layout from the member offsets in 0xB0460 / 0xB06F0 / 0xB0A30.
#ifndef FRONTEND_ONLINE_SCREENS_C_VT_003ABF9C_H
#define FRONTEND_ONLINE_SCREENS_C_VT_003ABF9C_H

#include "frontend/online/onlinescreens.h"

class COnlineScreen3ABF9C : public CScreen
{
public:
    void Slot0();                       // 0xB0A30: dispatches on m_phase
    void Slot1();                       // 0x20CD0 (the shared empty function)
    // 0xB2350 (this EAX, `second` on the stack, ret 4): shows the lobby result prompt.
    void ShowResultPrompt(int second);
    // Phase handlers of Slot0 (m_phase 0..5), not decompiled except PollBack (placeholder names).
    void Func_B1080();                  // 0xB1080 (this EDI)
    void Func_B0D20();                  // 0xB0D20 (this EAX)
    void Func_B0AC0();                  // 0xB0AC0 (this on the stack, ret 4)
    void Func_B1A70();                  // 0xB1A70 (this EBX; not decompiled; p366_fron)
    void Func_B0E50();                  // 0xB0E50 (this EAX)
    void Func_B1190();                  // 0xB1190 (this EAX)
    void Func_B08A0();                  // 0xB08A0 (this EAX; p129_hot)
    void Func_B06F0();                  // 0xB06F0 (this EAX)
    void Func_B1660();                  // 0xB1660 (this EAX; not decompiled; p371_fron)
    void PollBack();                    // 0xB15A0 (this ESI): waits for the back prompt

    char m_pad04[0xf05 - 0x04];
    char m_phase;                       // +0xF05
    char m_pad0f6[0xf30 - 0xf06];
};
typedef char CheckSize_COnlineScreen3ABF9C[sizeof(COnlineScreen3ABF9C) == 0xf30 ? 1 : -1];

// 0xB1EA0 (screen and first row on the stack, ret 8; p355: added, not decompiled, placeholder name): fills the rows from `first`.
bool __stdcall Func_B1EA0(COnlineScreen3ABF9C *screen, int first);

// 0xB23F0 (rank=EAX, dst and column on the stack, ret 8): text of one leaderboard field.
void __stdcall FormatRankField(int rank, unsigned short *dst, int column);

#endif
