// net_r353: the game's source file of row 353 of config/xcu/header_profiles.csv. Part of C_vt_003AC6E8.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
// Network player record (vtable 0x003AC6E8, 8 live instances at g_netSession+0x9A60, 0x4DB0 bytes)
// and the message helpers around it (config/tu_split.csv tu 364, 0xFF090-0x104410). Only the
// small functions are decompiled here so far. Names are placeholders.
#define OWN_g_localSlotA            // (b6x) config/inobject_keep.txt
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include <string.h>
#include <math.h>
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "core/vec4.h"
#include "core/vec4init.h"
#include "core/matrix.h"
#include "core/anglebetween.h"  // AngleBetween 0xFF160 (header inline, out of line here)
#include "render/water.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"   // g_slotCars, CSlotCar
#include "vehicle/vehiclesim.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "race/flowrecord.h"
#include "app/racetask.h"
#include "cg1/netclock.h"
#include "cg1/peerjoin.h"
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "vehicle/entitytable.h"
#include "vehicle/crashprops.h"
#include "hud/racestate.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modec.h"
#include "gamemodes/modes007.h"
#include "score/scoreprogress.h"
#include "debug/entitymgr.h"
#include "vehicle/collisionhull.h"   // Vec4Min, Vec4Max

// 0x005A3760: the lobby clock base (the front end's g_fe_5A375A+0x6 in onlinefe.h; a dword here).
#define g_netClockBase IN_OBJECT(g_netSession, 0x30de0, int *)  // 0x005A3760
#include "game/snapshotin.h"                    // k2x: g_snapshotIn.header (0x004D5144)

#define NET_PLAYER_FIELD(p, type, off) (*(type *)((char *)(p) + (off)))

// The player a handler's message belongs to (null for the local one), as net_013.cpp's FindSender.
static __forceinline CNetPlayer *MsgPlayer(CNetSession *session, int id)
{
    if (id == session->m_localPlayerId)
        return 0;
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i] && session->m_players[i]->id == id)
            return session->m_players[i];
    return 0;
}
void HandleFE100(CNetMsgHeader *msg, int unused, CNetSession *session);        // 0xFE100 (below)
struct SMsgSnapHeader
{
    CNetMsgHeader hdr;                          // +0x00
    int           data[0x18];                   // +0x10
};

// FUNCTION: 0x000fe100 HandleFE100
// Takes the snapshot header a player sent and notes that it came (+0x4F8).
void HandleFE100(CNetMsgHeader *msg, int unused, CNetSession *session)
{
    CNetPlayer *player = MsgPlayer(session, msg->seq);
    if (player && g_snapshotIn.header) {
        if (msg->flags & NETMSG_PENDING) {
            memcpy(g_snapshotIn.header, ((SMsgSnapHeader *)msg)->data, sizeof(((SMsgSnapHeader *)msg)->data));
            msg->flags &= ~NETMSG_PENDING;
        }
        NET_PLAYER_FIELD(player, unsigned char, 0x4f8) = 1;
    }
}
#include "core/startvalue.h"
#include "core/vec4init.h"
