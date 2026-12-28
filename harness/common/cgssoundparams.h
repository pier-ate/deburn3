// Stand-in copy of CgsSoundParams::CgsSoundParams (0x001CD180, src/cg1/audio/audioengine.cpp) for
// harnesses whose targets construct a CgsSoundParams (the game calls it out of line; esc39). Include
// it from one harness/<tu>.*.cpp file of the TU. Keep in step with the src definition.
#ifndef HARNESS_CGSSOUNDPARAMS_H
#define HARNESS_CGSSOUNDPARAMS_H
#include "audio/soundparams.h"

CgsSoundParams::CgsSoundParams() : CSoundParams(NoInit())
{
    m_z = m_y = m_x = 1.175494351e-38f;
    m_vx = 0.0f;
    m_vy = 0.0f;
    m_vz = 0.0f;
    m_sound = 0;
    m_volume = -1.0f;
    m_pitch = -1.0f;
    m_frequency = -1.0f;
    m_pan = 1.175494351e-38f;
    m_startDelay = 0.0f;
    m_maxDistance = 50.0f;
    m_minDistance = 15.0f;
    m_startSample = -1;
    m_priority = 0;
    m_looped = false;
    m_ignoreVolumeOption = false;
}

#endif
