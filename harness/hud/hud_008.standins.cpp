// Callee and global stand-ins for src/hud/hud_008.cpp's 0x521F0 (UpdateRaceTimeView, NONMATCHING draft): just enough to link.
#include "hud/timewidget.h"
#include "audio/sfxplayer.h"
#include "game/racers.h"
#include "game/savegame.h"
#include "assets/events.h"

static void (*volatile g_fp521)();
static volatile int g_sink521;

CSfxPlayer g_sfx;
CRaceState g_raceState;
SGameProgress g_progress;
CTextBank *g_textBank;
CVec4 g_hudColourHi, g_hudColourLo, g_hudWhite;
float g_hudSmall, g_hudHeight;

void CSfxPlayer::PlayCountdownTick5(float left) { g_sink521 = (int)left; g_fp521(); }
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade) { g_sink521 = channel + (int)id; g_fp521(); }
int FindTrackIndex(CgsID id) { g_sink521 = (int)id; return g_sink521; }
void CHudSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height, float scale,
                         unsigned char flags, float maxWidth, const CVec2 *pivot, const wchar_t *text)
{
    g_sink521 = (int)pos + (int)colour + (int)colour2 + (int)pivot + (int)text + flags;
    g_fp521();
}
void CHudSprite::SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour,
                          struct CTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags)
{
    g_sink521 = (int)pos + (int)pivot + (int)size + (int)colour + (int)texture + (int)uv0 + (int)uv1 + flags;
    g_fp521();
}
