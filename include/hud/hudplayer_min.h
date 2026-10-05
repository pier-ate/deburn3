// Minimal view of CHud / CHudPlayer (full definitions: hud/hudwidget.h) for TUs that cannot include
// hudwidget.h because cg1/twod.h's D3DDevice_SetPalette declaration clashes with <D3D8.h>.
// Same type names and sizes, so the mangled names match. Never include together with hudwidget.h.
#ifndef HUD_HUDPLAYER_MIN_H
#define HUD_HUDPLAYER_MIN_H
#ifndef HUD_HUDWIDGET_H
struct CHudPlayer
{
    char pad[0x70];
    void SetState(int state);           // 0x00053D20 (this=EDI, state=EAX)
};
struct CHud
{
    CHudPlayer players[3];
    char       pad150[0x174 - 0x150];
    int        m_174;                   // 0x174 the game mode's HUD layout (hudwidget.h)
    bool Setup();                       // 0x00052AB0 (this=EBX; hudwidget.h)
};
typedef char CheckSize_CHudMin[sizeof(CHud) == 0x178 ? 1 : -1];
extern CHud g_hud;                      // 0x0054F900
#endif
#endif
