// Sound manager virtuals and volume (provisional; config/tu_split.csv tu 393, 0x1356A0-0x1357E0,
// .CRT$XCU segment 374; header blocks H1 H2 H3 H5 H4). vtable 0x3AD174.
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
void CSoundMgr::Slot0()
{
    PauseVoices();
    if (!(m_musicFlags & 0x10))
        IDirectSoundStream_Pause((LPDIRECTSOUNDSTREAM)m_musicStream, DSSTREAMPAUSE_PAUSE);
}

// FUNCTION: 0x00135710
// vtable slot 1: resume.
void CSoundMgr::Slot1()
{
    if (!(m_musicFlags & 0x10))
        IDirectSoundStream_Pause((LPDIRECTSOUNDSTREAM)m_musicStream, DSSTREAMPAUSE_RESUME);
    ResumeVoices();
}

// FUNCTION: 0x00135740  (esc38: the XMM0/XMM1 swap came from the driver escaping g_sfxGainCScale, which the game never writes)
// Sets the effects volume (0.1 .. 1).
void CSoundMgr::SetSfxVolume(float volume)
{
    volume = ClampF(volume, g_k3A69C4, 1.0f);
    SetSfxGains(volume);
    m_sfxVolume = (unsigned char)(volume * 255.0f);
}
