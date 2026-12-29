// The handler of the message that carries the header of the snapshot: the recording of the best crash of a Crash Party round, which
// its player sends to the others.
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
#include "core/inobject.h"
#include <string.h>
#include <math.h>
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "core/vec4.h"
#include "core/vec4init.h"
#include "core/matrix.h"
#include "core/anglebetween.h"  // AngleBetween 0xFF160 (header inline, out of line here)
#include "render/viewrender.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"   // g_slotCars, CSlotCar
#include "vehicle/vehiclesim.h"
#include "game/racers.h"
#include "game/b3game.h"
#include "race/flowrecord.h"
#include "app/racetask.h"
#include "cg1/netclock.h"
#include "cg1/networkheadset.h"
#include "traffic/trafficcar.h"
#include "world/trafficsystem.h"
#include "vehicle/entitytable.h"
#include "vehicle/crashdirector.h"
#include "hud/playercars.h"
#include "audio/sfxplayer.h"
#include "gamemodes/onlinemodeglobals.h"
#include "gamemodes/offlinemodes.h"
#include "score/scoreprogress.h"
#include "world/entitymgr.h"
#include "vehicle/collisionhull.h"   // Vec4Min, Vec4Max

// 0x005A3760: the network clock when the event began, -1 = not yet (CNetSession::m_clockBase).
#define g_netClockBase IN_OBJECT(g_netSession, 0x30de0, int *)  // 0x005A3760
#include "game/snapshotin.h"                    // g_snapshotIn.header (0x004D5144)

// The player a handler's message belongs to (null for the local one), as snapshothandlers.cpp's FindSender.
static __forceinline CNetPlayer *MsgPlayer(CNetSession *session, int id)
{
    if (id == session->m_localPlayerId)
        return 0;
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i] && session->m_players[i]->id == id)
            return session->m_players[i];
    return 0;
}
void HandleSnapHeader(CNetMsgHeader *msg, int unused, CNetSession *session);        // 0xFE100 (below)
// The message with the header of the snapshot; the snapshot itself follows in pieces (CNetMsgData).
struct SMsgSnapHeader
{
    CNetMsgHeader hdr;                          // +0x00
    int           data[0x18];                   // +0x10
};

// FUNCTION: 0x000fe100 ?HandleSnapHeader@@
// Takes the snapshot header a player sent and notes that it came.
void HandleSnapHeader(CNetMsgHeader *msg, int unused, CNetSession *session)
{
    CNetPlayer *player = MsgPlayer(session, msg->senderId);
    if (player && g_snapshotIn.header) {
        if (msg->flags & NETMSG_PENDING) {
            memcpy(g_snapshotIn.header, ((SMsgSnapHeader *)msg)->data, sizeof(((SMsgSnapHeader *)msg)->data));
            msg->flags &= ~NETMSG_PENDING;
        }
        player->m_snapHeaderReceived = 1;
    }
}
#include "core/startvalue.h"
#include "core/vec4init.h"
