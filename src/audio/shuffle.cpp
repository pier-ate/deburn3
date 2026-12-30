// The random order of the DJ's pieces (ShuffleBytes; that of the songs is made in musicplayer.cpp) and the start of the music stream
// (CMusicStream::Init; the rest of the class is in musicstream.cpp). That Init stands here shows in this file's own constants.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include <stdio.h>
#include <string.h>
#include "cg1/cgsid.h"
#include "audio/musicplayerdata.h"
#include "camera/tracktables.h"
#include "audio/soundmgr.h"
#include "cg1/audioengine.h"
#include "game/racers.h"
#include "game/b3game.h"
#include "frontend/widgetmgr.h"
#include "core/conv.h"
#include "app/feloadtask.h"
#include "input/options.h"
#include "cg1/unicode.h"
#include "audio/musicpreset.h"
#include "vehicle/snapshotbuffer.h"
#include "render/eatrax.h"
#include "core/textbank.h"
#include "race/playerflow.h"            // g_playerFlows (0x154A70)
#include <math.h>
#include "audio/musicstream.h"
#include "audio/musicplayer.h"          // CMusicPlayer::LoadSoundtrack
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the game's order.
const float krMusicFront  = 1.0f;                                       // the four levels that CMusicStream::Init sets
const float krMusicRear   = 0.83f;
const float krMusicCentre = 0.0f;
const float krMusicSub    = 0.14f;

const int knMusicBlockSamples = 2048;
extern const float krStreamBlockTime = (float)knMusicBlockSamples / 44.1f; // 0x005A8A08 46.4399 milliseconds of 2048 samples (read in musicplayer.cpp)

// FUNCTION: 0x001556c0 ShuffleBytes
// Puts the bytes in a random order. Only the order of the DJ's pieces is shuffled with it (CMusicPlayer::ShuffleDjOrder); the songs
// have ShuffleShorts.
void ShuffleBytes(unsigned count, unsigned char *bytes)
{
    for (unsigned i = 0; i < count; i++) {
        unsigned j = g_soundRandom.Int() % (count - i) + i;
        unsigned char t = bytes[i];
        unsigned char u = bytes[j];
        bytes[j] = t;
        bytes[i] = u;
    }
}

// FUNCTION: 0x00155720
// Creates the 44.1kHz stereo DirectSound stream, sets up its mix bins, claims the shared music buffer if available, counts the user's soundtracks and resets playback state.
void CMusicStream::Init()
{
    DSSTREAMDESC desc = { 0 };
    WAVEFORMATEX format = { 0 };
    XSOUNDTRACK_DATA data = { 0 };
    format.wBitsPerSample = 16;
    desc.dwMaxAttachedPackets = MUSIC_PACKETS;
    desc.dwFlags = 0;
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = 44100;
    format.nBlockAlign = 4;
    format.nAvgBytesPerSec = 44100 * 4;
    desc.lpwfxFormat = &format;
    desc.lpfnCallback = PacketDone;
    desc.lpvContext = this;
    DirectSoundCreateStream(&desc, &m_stream);

    m_mixPairs[0].dwMixBin = DSMIXBIN_FRONT_LEFT;
    m_mixPairs[1].dwMixBin = DSMIXBIN_FRONT_RIGHT;
    m_mixPairs[2].dwMixBin = DSMIXBIN_BACK_LEFT;
    m_mixPairs[3].dwMixBin = DSMIXBIN_BACK_RIGHT;
    m_mixPairs[4].dwMixBin = DSMIXBIN_FRONT_CENTER;
    m_mixPairs[5].dwMixBin = DSMIXBIN_LOW_FREQUENCY;
    m_mixBins.dwMixBinCount = 6;
    m_mixBins.lpMixBinVolumePairs = m_mixPairs;
    m_stream->SetMixBins(&m_mixBins);
    SetMixLevels(krMusicFront, krMusicRear, krMusicCentre, krMusicSub);
    m_stream->SetHeadroom(0);

    BYTE *musicBuffer;
    if (g_memoryManager.m_musicBuffer.mode >= 0 && g_memoryManager.m_musicBuffer.mode != g_memoryManager.mode) {
        musicBuffer = 0;
    } else if (g_memoryManager.m_musicBuffer.busy) {
        musicBuffer = 0;
    } else {
        musicBuffer = ((BYTE *)g_memoryManager.m_musicBuffer.address);
        g_memoryManager.m_musicBuffer.busy = -1;
    }
    m_buffer = musicBuffer;
    m_bufferSize = g_memoryManager.m_musicBuffer.size;

    HANDLE findHandle = XFindFirstSoundtrack(&data);
    if (findHandle != INVALID_HANDLE_VALUE) {
        do
            m_numSoundtracks++;
        while (XFindNextSoundtrack(findHandle, &data));
        XFindClose(findHandle);
    }

    memset(m_packetStatus, 0, sizeof(m_packetStatus));
    m_decoder = 0;
    m_soundtrack = 0;
    m_song = 0;
    m_flags = 0;
    m_packetsDone = 0;
    m_file = 0;
    m_fileHandle = INVALID_HANDLE_VALUE;
    m_state = MUSIC_IDLE;
    m_mode = ONCE;
    m_volume = 0.0f;
    g_musicRandom.b = 0x02B9D6F8;
    g_musicRandom.a = 0xFD462907;
}
extern CRandom g_musicRandom;
