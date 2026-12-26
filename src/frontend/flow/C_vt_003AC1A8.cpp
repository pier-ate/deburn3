// C_vt_003AC1A8: the game's source file of row 175 of config/xcu/header_profiles.csv. Part of flow_019.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "net/sessionhost.h"         // IsSessionHost (esc41)
#include "frontend/online/lobbyflow.h"
#include "core/conv.h"
#include <string.h>
#include "frontend/flowscreens.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABE54.h"
#include "cg1/xnetlink.h"               // SetTitleKey
#include "game/eventrequest.h"
#include "frontend/flow_p15.h"             // OnlineListOpenOn
#include "frontend/online/screens_C_vt_003ABE04.h"
#include "gamemodes/modetext.h"             // FormatWithText (0x6D4C0)
#include "gamemodes/modec.h"                // g_feFade
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "assets/events.h"                  // GetEventTrack, FindTrackIndex
#include "camera/tracktables.h"             // GetTrackRegion
#include "frontend/randomunlock.h"          // PickRandomUnlocked

template <class T> static inline T &FieldAt(void *p, int off) { return *(T *)((char *)p + off); }

struct SFlowState1A8 : CState
{
    int m_mode;                         // +0x18
};
static inline SFlowState1A8 *View1A8(C_vt_003AC1A8 *s)
{
    return static_cast<SFlowState1A8 *>(static_cast<CState *>(s));
}

#define g_fe_564900 IN_OBJECT(g_screenMgr, 0xb570, unsigned char (*)[])  // 0x00564900 the game-setup screen (g_screenMgr.m_sB570, C_vt_003ABECC)

// A 64-bit id from its two halves (stored apart in the lobby records). The union form matters: a shift / or composes
// the value in registers, dword stores into the target schedule differently (0x6D100 22 -> 0).
static __forceinline CgsID JoinId(unsigned lo, unsigned hi)
{
    union { CgsID id; unsigned half[2]; } r;
    r.half[0] = lo;
    r.half[1] = hi;
    return r.id;
}

// FUNCTION: 0x0006d100 ?OnMessage@C_vt_003AC1A8@@ (h15c 22 -> 0: both ids through JoinId, m_mode stored first. Tried before: esc301, with m_mode = 2 right after the g_fe_463B00 store: track as two dword stores into g_tourTrack 26, all four as dword stores 26, track+event as two CgsID locals 29 (no extra insns, the event copy takes EDX/ESI), 64-bit compose 52/54, patched-hi copy 39; m_mode late + dword stores 25; frame, dispatch, jump table and every call match; only the state-1 arm's four tour stores schedule differently: game loads 9C/B0, stores track.lo, loads B4, stores track.hi, loads B8, pushes the two screen constants, then stores event.lo/hi; ours interleaves with three registers and sinks the m_mode store to the call; tried: CgsID 64-bit compose (track: worse), lo/hi locals per pair, direct dword stores, event as one CgsID copy (same), m_mode=2 after the tour stores (26->25), escaping g_tourTrack/g_tourEvent/g_fe_463B00; suspect: scheduling/aliasing of the request block view; best score 25. esc110: the game's eax/ecx-only sequence is two back-to-back 64-bit copies (lo/hi load, store, next pair); the track built in a CgsID local and copied whole gives 22; with m_mode=2 right after the g_fe_463B00 store (where the game has it) the m_mode store lands right but the copies spread to EDX (26), and the local + early m_mode moves the msg-0 arm's registers (35))
// Message handler of the keyboard-result state: msg 0 clears the request block (g_screenMgr.m_s4BFC+4),
// msg 3 resets the lobby session and reopens the keyboard, msg 5 acts on a screen result (a) by the
// sub-state (m_mode): 0..2 go through the lobby list set-up, 3 returns to the previous screen.
void C_vt_003AC1A8::OnMessage(int msg, int context, int a, int b)
{
    CONV_ALIGN_NEED();      // the original holds an 8-aligned temporary here (deleted)
    COnlineScreen3ABE54 *kbd = (COnlineScreen3ABE54 *)&g_screenMgr.m_s4BFC;
    char *req = (char *)&g_screenMgr.m_s4BFC + 4;
    switch (msg) {
    case 5:
        switch (a) {
        case 0:
        case 1:
        case 2:
            switch (View1A8(this)->m_mode) {
            case 2:
                g_netSession.Func_1B7AB0(g_netSession.m_lobby.m_userId);
                g_netSession.Func_1B81B0();
                {
                    const char *info = (const char *)LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self');
                    SetTitleKey(info == 0 ? 0 : info + 0x198);
                }
                g_menuFlow.SetState(kState_590, 0);
                break;
            case 1:
                g_fe_463B00 = FieldAt<int>(req, 0x14);
                View1A8(this)->m_mode = 2;
                g_tourTrack = JoinId(FieldAt<unsigned>(req, 0xC), FieldAt<unsigned>(req, 0x20));
                g_tourEvent = JoinId(FieldAt<unsigned>(req, 0x24), FieldAt<unsigned>(req, 0x28));
                OpenOnlineScreen98E80(&g_screenMgr.m_s4CEC, req);
                break;
            case 0:
                View1A8(this)->m_mode = 1;
                g_fe_564900[0x701] = 0;
                g_fe_564900[0x702] = 0;
                OpenOnlineScreen995F0(req, g_fe_564900, true);
                break;
            }
            break;
        case 3:
            switch (View1A8(this)->m_mode) {
            case 0:
            case 2:
                g_menuFlow.SetState(kState_928, 0);
                break;
            case 1:
                View1A8(this)->m_mode = 0;
                kbd->Activate();
                break;
            }
            break;
        case 0x1B:
            if (View1A8(this)->m_mode == 0)
                kbd->Func_989F0();
            break;
        case 0x1A:
            if (View1A8(this)->m_mode == 0)
                kbd->ClearResult();
            break;
        case 0x19:
            return;
        }
        break;
    case 3:
        View1A8(this)->m_mode = 0;
        g_netSession.Func_1B7CC0();
        g_netSession.Func_FDAC0();
        kbd->Activate();
        break;
    case 0:
        memset(req, 0, 0x3C);
        FieldAt<int>(req, 8) = 6;
        FieldAt<unsigned char>(req, 0x1F) = 3;
        FieldAt<unsigned>(req, 0x18) = (FieldAt<unsigned>(req, 0x18) & 0xFF01FFFF) | 0x10000;
        break;
    }
}
