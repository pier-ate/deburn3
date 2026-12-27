// The sound manager's pause and resume (vtable 0x3AD174) and the volume of the effects.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include <xtl.h>
#include "audio/soundmgr.h"
#include "core/maths.h"                // ClampF
#include "core/rdataconst.h"           // g_k3A69C4

// FUNCTION: 0x001356a0 ?StopAll@CSoundMgr@@
// Header inline (soundmgr.h); this is the out-of-line copy heading the module (this in ESI).
HEADER_INLINE(void CSoundMgr::StopAll())

// FUNCTION: 0x001356e0
// vtable slot 0: pause.
void CSoundMgr::PauseAll()
{
    PauseVoices();
    if (!(m_musicFlags & 0x10))
        IDirectSoundStream_Pause((LPDIRECTSOUNDSTREAM)m_musicStream, DSSTREAMPAUSE_PAUSE);
}

// FUNCTION: 0x00135710
// vtable slot 1: resume.
void CSoundMgr::UnpauseAll()
{
    if (!(m_musicFlags & 0x10))
        IDirectSoundStream_Pause((LPDIRECTSOUNDSTREAM)m_musicStream, DSSTREAMPAUSE_RESUME);
    ResumeVoices();
}

// FUNCTION: 0x00135740
// Sets the effects volume (0.1 .. 1).
void CSoundMgr::SetSfxVolume(float volume)
{
    volume = ClampF(volume, g_k3A69C4, 1.0f);
    SetSfxGains(volume);
    m_sfxVolume = (unsigned char)(volume * 255.0f);
}
