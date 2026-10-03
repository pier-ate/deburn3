// Ambient and vehicle sound banks (provisional; config/tu_split.csv tu 408, 0x142550-0x14A4E0,
// .CRT$XCU segment 389; header blocks H1 H2 H3 H5 H4). Only the small functions are decompiled so far.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h5.h"
#include "core/hconst/h4.h"
#include "audio/audio014.h"

// FUNCTION: 0x00142c80
void CAmbientLoop::StopVoice()
{
    CSfxVoice *v = m_voice;
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        m_voice = 0;
        m_1c = 0;
    }
    m_04 = 0;
}

// FUNCTION: 0x00146280
void CAmbientAudio::ReleaseAll()
{
    for (int i = 0; i < 16; i++) {
        m_slots[i].Release();
        m_loops[i].Release();
    }
}

// FUNCTION: 0x00146480 (NONMATCHING the game hoists the 0.25f threshold into XMM0 before the loop and compares level > xmm0; ours keeps it a memory operand and aligns the loop; tried: literal, 0.25f < level, const local, float local, do-while pointer loop, continue chain, level in a local)
bool CAmbientAudio::IsAnyAudible()
{
    float limit = 0.25f;
    for (int i = 0; i < 16; i++) {
        CAmbientSlot &slot = m_slots[i];
        if (slot.m_00 && slot.m_voice && slot.m_voice->IsPlaying() && slot.m_15 < 8) {
            float level = slot.m_level;
            if (level > limit)
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x0014a490
void CVehicleSoundBanks::Init()
{
    CWaveBank *bank = (CWaveBank *)(m_pad + 8);
    bank->Init();
    bank->m_5e = true;
    bank->m_98 = 0;
    CVehicleSoundSlot *slots = (CVehicleSoundSlot *)(m_pad + 0xD0);
    for (int i = 0; i < 5; i++) {
        slots[i].bank.Init();
        slots[i].bank.m_5e = false;
        slots[i].m_c8 = false;
    }
}
