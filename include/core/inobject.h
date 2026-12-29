// The game's big static objects, and IN_OBJECT for a place inside one of them.
//
// Most of the game's state lies in the few big objects declared below. The world, for example, is one CB3World at 0x0060EA00; its
// clock, road network, cars, effects and race state are members of it, not globals of their own.
// Where the source still names such a member as if it were a global of its own, IN_OBJECT(object, offset, pointerType) is that
// member, to read or to write: the thing `offset` bytes into the object. It makes no new variable, and nothing checks the offset
// or the type. pointerType is a pointer TO the member's type: IN_OBJECT(g_world, 0x20, float *) is a float (the time of the race,
// g_worldTime), and a member that is itself a CFoo * is written with CFoo **.
// Prefer a real member (`g_game.current`) where the class has it.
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
// 0x0040E120, the sound manager's m_vehicleAudio. It must be this member and not an object of its own: its UpdateGameAudio
// finds the music player (this + 0x34C8) in the memory behind it.
#define g_vehicleAudioMgr IN_OBJECT(g_soundMgr, 0x2E10, CVehicleAudioMgr *)
extern CB3Game     g_game;              // 0x004A71A0
extern CWidgetMgr  g_widgetMgr;         // 0x0054FF30
extern CScreenMgr  g_screenMgr;         // 0x00559390
extern CNetSession g_netSession;        // 0x00572980
extern CB3World    g_world;             // 0x0060EA00

#endif
