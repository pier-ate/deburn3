// Audio TU (config/tu_split.csv tu 417, 0x155FD0-0x156400, .CRT$XCU segment 398).
// Not yet attempted: 0x155FD0 CProximityAudio::Update (0x321 bytes, this on the stack, ret 4);
// it needs stand-ins for 0x1AD4A0, 0x19D360 (ray cast), 0x13BD0 and 0x116A0 first.
#include "core/hconst/h2.h"
#include "core/hconst/h1.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "audio/soundmgr.h"
#include "audio/proximityaudio.h"

static const CgsID kProximitySound = 0xB9268EAB393CD7C0ui64;   // 0x0039D670 (const data)
static float s_pitchRange = 0.4f;                              // 0x005A8A40 (seg 398, TU-local)

// FUNCTION: 0x00156300 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// NONMATCHING: callee conventions. The game passes the sound id to FindSound in EBX (flags pushed)
// and Play gets this=ESI, params=EDI; the harness stand-ins get flags in EDI and the two Play
// registers swapped. The parameter block and the x87 frequency maths otherwise line up.
// Position in EAX; volume and pitch on the stack. `this` is unused, so LTCG drops it, but the
// method keeps thiscall's callee-pop (ret 8).
void CProximityAudio::PlaySound(const CVec4 &pos, float volume, float pitch)
{
    CSoundParams params;
    params.m_maxDistance = 64.0f;
    params.m_priority = 10;
    params.m_volume = volume;
    params.m_x = pos.x;
    params.m_y = pos.y;
    params.m_z = pos.z;
    params.m_sound = g_soundMgr.m_banks.FindSound(&kProximitySound, 1);
    params.m_frequency = (s_pitchRange * pitch + 0.8f) * params.m_sound->m_data->m_sampleRate;
    g_soundMgr.m_player.Play(&params);
}
