// A place inside one of the game's big static objects, for the names that src/ gives to their members (b6x).
//
// The game has ONE object at 0x0060EA00 (CB3World); its clock, road network, cars, effects and race state are members of it.
// Code decompiled before that was known declared each member as a global of its own. IN_OBJECT(g_world, 0x20, float *) is that
// member as an lvalue: the same instructions, but the final link gets one object and not several hundred, most of which nobody
// defines (they would read zero). Written by tools/membername.py. Prefer a real member (`g_game.current`) where the class has it.
#ifndef CORE_INOBJECT_H
#define CORE_INOBJECT_H

#define IN_OBJECT(object, offset, pointerType) (*(pointerType)((char *)&(object) + (offset)))

struct CVehicleAudioMgr;
class CEventRequest;
extern CEventRequest g_eventRequest;    // 0x00463AF0 (to 0x00463C68; game/eventrequest.h)
class CCarSlots;
extern CCarSlots   g_carSlots;          // 0x00464018 (+0x400 the front end's textures, +0x63C the HUD's: SCarSlotTextures)
class CSoundMgr;
struct CB3Game;
class CWidgetMgr;
class CScreenMgr;
struct CNetSession;
class CB3World;
extern CSoundMgr   g_soundMgr;          // 0x0040B310
// 0x0040E120, the sound manager's m_vehicleAudio (q34x). It was an object of its own, so its Func_13EF40 found the music player
// (this + 0x34C8) in the memory behind it.
#define g_vehicleAudioMgr IN_OBJECT(g_soundMgr, 0x2E10, CVehicleAudioMgr *)
extern CB3Game     g_game;              // 0x004A71A0
extern CWidgetMgr  g_widgetMgr;         // 0x0054FF30
extern CScreenMgr  g_screenMgr;         // 0x00559390
extern CNetSession g_netSession;        // 0x00572980
extern CB3World    g_world;             // 0x0060EA00

#endif
