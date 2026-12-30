// Minimal view of CB3HUDManager / CB3HUD (full definitions: hud/hudwidget.h) for files that cannot include
// hudwidget.h because cg1/twod.h's D3DDevice_SetPalette declaration clashes with <D3D8.h>.
// Same type names and sizes. Never include it together with hudwidget.h.
#ifndef HUD_HUDPLAYER_MIN_H
#define HUD_HUDPLAYER_MIN_H
#ifndef HUD_HUDWIDGET_H
struct CB3HUD
{
    char pad[0x70];
    void SetState(int state);           // 0x00053D20 (this=EDI, state=EAX)
};
struct CB3HUDManager
{
    CB3HUD players[3];                      // there are two; the third stands for the letterbox flag and the colours behind them
    char       pad150[0x174 - 0x150];
    int        hudLayout;                   // 0x174 the game mode's HUD layout (hudwidget.h)
    bool Setup();                       // 0x00052AB0 (this=EBX; hudwidget.h)
};
typedef char CheckSize_CHudMin[sizeof(CB3HUDManager) == 0x178 ? 1 : -1];
extern CB3HUDManager g_hudManager;                      // 0x0054F900
#endif
#endif
