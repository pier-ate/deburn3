// C_vt_003A94FC: the game's source file of row 441 of config/xcu/header_profiles.csv. Part of cameratuning.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include <xmmintrin.h>
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "audio/sound3d.h"
#include "camera/cameratuning.h"
#include "camera/C_vt_003A93BC.h"
#include "camera/C_vt_003A94FC.h"
#include "camera/C_vt_003A9C28.h"
#include "camera/C_vt_003A9AB8.h"
#include "race/flowrecord.h"
#include "world/trafficnet.h"
#include "traffic/trafficcar.h"
#include "render/water.h"
#include "core/maths.h"
#include "core/byval.h"                 // Get
#include "core/conv.h"
#include "score/scoregate.h"           // CMoveSegment::RecipExtent
#include <string.h>
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "vehicle/vehiclesim.h"
#include "game/raceobj.h"
#include "ai/aiavoidance.h"
#include "ai/airoad.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"
#include "game/racers.h"
#include "input/options.h"
#include <stdio.h>

// The file's own constants, in the game's order (row 441 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krChaseLargestAngle  = 35.0f;
const float krChaseLargestHeight = 5.5f;

// The shot subject as SubjectEye sees it.
struct CShotLiveEye
{
    char  pad00[0x30];
    CVec4 m_pos;                // +0x30
};

// The car object of a slot as the camera sees it (the racer holding the lane and segment at +0x13F4, the
// live record whose +0x30 is the position at +0x204), and the lane's segment table.
struct CChaseCar
{
    char          pad00[0x204];
    CShotLiveEye *m_live;       // +0x204
    char          pad208[0x13F4 - 0x208];
    CKeyObj      *m_key;        // +0x13F4
};
struct CLaneSeg                 // 10 bytes
{
    char          pad00[3];
    unsigned char m_type;       // +3 (low 3 bits: 5 = corner)
    unsigned char m_4;          // +4 0xFF = no outer lane
    unsigned char m_5;          // +5 0xFF = no inner lane
    char          pad06[4];
};
struct CLaneTable
{
    char            pad00[8];
    CLaneSeg       *m_segs;     // +8
    unsigned short  m_count;    // +0xC
    bool            m_wrap;     // +0xE
};
struct CLaneHolder { char pad00[4]; CLaneTable *m_table; };

// FUNCTION: 0x0015ef20 ?Setup@CChaseState@@QAEXHH@Z
// (esc300 3 -> MATCH: the last ECX/EAX pair was the &pos temp; a `CShotLiveEye *live = car->m_live;` local
// and `&live->m_pos` in the call give the game's `mov ecx,[ecx+0x204]; add ecx,0x30`. Older note: convention (this=EBX, slot=EAX, mode=EDX), registers (idx=ESI, lane=EDI), blocks and branches match; the compiler schedules the idx*5 computation after the table loads (game: before) and uses ECX-first/DL-temp in the segment tests; tried: ternary vs if for the 90/35 pitch, member vs free function, goto vs flag for the corner result, declaration order of idx/lane; esc148 79 -> 71: the corner walk decrements its counter first (ClearAhead's `count--` at the top, `while (n != 0)`), so `add ecx,0xffff` sits before the cmp as in the game; the corner decision as a __forceinline bool helper scored 108; hk6_05: seg local vs lane->m_table->m_segs[idx] re-read at each test, is5 local, m_5c store before the pitch, if-statements for the pitch (88), o-based table reload: all 71 or worse; suspect: the game does not hoist the [lane+4]/[table+8] table load above the mode test, ours CSEs it into a pre-branch load (edx) and the idx*5 temp lands in EAX not EDX; esc254 from ddc 71 -> 20: no `c` copy (plain member stores), lane read before idx straight through car->m_key, if/else pitch, seg after the pitch, pos local, the corner walk re-reading lane->m_table each test; esc297 20 -> 3: a `found` flag set in the loop (break) and `if (!found) inner = d > 0.5f; else inner = 0.5f > d;` after it gives the game's cross-jump direction (the found tail owns the shared jbe/mov al,1; a ternary, `if (found)` first, or goto found all keep 20); left: ECX/EAX for the dead &pos temp (pos inline in the call 20, pos declared before the seg tests 23, seg local vs re-read, inner declared earlier: all 3); best score 3)
// Sets the chase camera up behind racer `slot`: mode 0/1/2 pick the pitch (90 / 0 / 90 or 35) and which side
// of the lane the camera swings to (the lane's corner direction one segment ahead decides).
void CChaseState::Setup(int slot, int mode)
{
    m_6c = slot;
    m_60 = 2.0f;
    m_64 = 6.0f;
    m_68 = 0.0f;
    m_74 = true;
    CChaseCar *car = (CChaseCar *)g_slotCars[slot].car;
    CLaneHolder *lane = (CLaneHolder *)car->m_key->m_18C4;
    float ang;
    unsigned short idx = car->m_key->m_18C8;
    if (mode == 2) {
        if ((lane->m_table->m_segs[idx].m_type & 7) == 5)
            ang = 90.0f;
        else
            ang = krChaseLargestAngle;
        m_5c = 60.0f;
    } else {
        m_5c = 0.0f;
        if (mode == 1)
            ang = 0.0f;
        else
            ang = 90.0f;
    }
    CLaneSeg *seg = &lane->m_table->m_segs[idx];
    bool inner;
    if (seg->m_4 == 0xFF) {
        inner = false;
    } else if (seg->m_5 == 0xFF) {
        inner = true;
    } else {
        CShotLiveEye *live = car->m_live;
        float d = AILaneOffset((CAISegHolder *)lane, idx, &live->m_pos);
        unsigned short n = 1;
        bool found = false;
        do {
            n--;
            if ((lane->m_table->m_segs[idx].m_type & 7) == 5) {
                found = true;
                break;
            }
            ++idx;
            if (idx >= lane->m_table->m_count) {
                if (!lane->m_table->m_wrap)
                    break;
                idx = 0;
            }
        } while (n != 0);
        if (!found)
            inner = d > 0.5f;
        else
            inner = 0.5f > d;
    }
done:
    m_54 = 180.0f;
    if (inner) {
        m_54 = 180.0f - ang;
        m_58 = 1.0f;
    } else {
        m_54 = ang + 180.0f;
        m_58 = -1.0f;
    }
}

// FUNCTION: 0x0015f0a0
// h3g: 16 -> MATCH with AILaneRight2 0x1744F0 taking (view, node, out) instead of (node, view, out).
// h1g: the eye is row 3 of the pose matrix itself (`pose.row[3] = TransformPoint(..)`, the game's slot 0x80 inside the
// matrix at 0x50), not a CVec4 q: with no block scopes that gives the game's frame (63 -> 30). car and live are read
// before out->m_10 is written. The look-at point is its own vector (`at`; 24 -> 17), `rise` is named (row.y + h operand
// order), and the pose's position comes from the LookBasis copy r, not from the matrix GetQuat reads (17 -> 16).
// The last 16 were the spill of car: the game loads m_drv into ECX and spills EAX after it. Tried for it, no change: a CShotSubject local, a view / node local, live declared before its load, the 60.0f named
// (31), car re-read from g_slotCars (57).
// Enter (slot 2): the orbit camera's first pose. Same maths as Update but the basis is built facing along the
// lane (AILaneRight2 + Emit), there is no ground snap and no Place; mvploop86: with this a trap the takedown
// camera (CFlowTimer::Apply -> state Enter) kept a zero pose and the screen went white.
bool C_vt_003A94FC::V02(CCamOut *out)
{
    CFollowCar *car = (CFollowCar *)g_slotCars[m_slot].car;
    CFollowLive *live = car->m_live;
    out->m_10 = 60.0f;
    m_50 = m_54;
    CVec4 right;
    AILaneRight2(car->m_drv->m_view, car->m_drv->m_node, &right);
    Emit((CCamCtl *)m_matRaw, (CShotSubject *)car, &right);
    float lim = krChaseLargestHeight - m_60;
    float rise = live->m_pos.y - Mat().row[3].y;
    float h = MinF(rise, lim);
    Mat().row[3].v = live->m_pos.v;
    Mat().row[3].y += h;
    CVec4 p;
    p.x = 0.0f;
    p.y = m_60;
    p.z = m_64;
    CMatrix pose;
    pose.row[3] = TransformPoint(Mat(), p);
    CVec4 at;
    at.v = live->m_pos.v;
    at.y = m_68 + at.y;
    CVec4 d;
    d = Vec4Sub(at, pose.row[3]);
    d.Normalise();
    CMatrix m = LookBasisCall(d, g_camUp);
    m.row[3] = pose.row[3];
    CMatrix r = m;
    pose = r;
    CQuatPos &shot = out->Pose();
    GetQuatOf(shot.rot, pose);
    shot.pos.v = r.row[3].v;
    return true;
}

// FUNCTION: 0x0015f270 ?Update@C_vt_003A94FC@@ (h16a MATCH, 35 -> 0: the eye height raised in place through `float &y = eye.y` (12: the same
// `y += h` on a plain local or on eye.y itself is still 35), and the real WorldSectionAt loop in the driver, unpinned (0))
// History, before h16a: 35, in the whole-program link 23; the stand-in without its pin on pos cost 0x1630D0 / 0x1631E0 /
// 0x162A90 their match.
// h3g (35 unchanged, about 50 forms): the snap result named or bound to a const reference 68-70, one variable shared by
// at / d / off 35-37, y summed in a local before the store 34 (not used). The driver's WorldSectionAt stand-in without its
// pin on pos: 25, but 0x162A90 / 0x1630D0 / 0x1631E0 lose their matches, also when CallSnap passes caller locals. Left: SnapToGroundShort's result has its own
// slot in the game (frame 0x114, ours 0x104) and the eye.y + h operand order.
// h1g: V02's levers (see there): `pose.row[3]` is the eye, `at` its own vector, the position from r; the sin / cos pair
// is a new vector `off`, and the distance is p.Length(). Left: SnapToGroundShort's return slot (the game gives it its
// own 0x10 at 0xd0, ours shares 0x20 with the other vectors: frame 0x114 vs 0x104), the this / car / rise spill order
// (44 / 4c / 48, ours 48 / 44 / 48), `eye.y + h` (ours h + eye.y). Tried, no change: y / h / lim / rise named or not,
// a pos reference, `at` declared first, m_stream result through a CVec4 (70), v[2] for the vectors (93).
// Orbits the followed car: the camera sits on a circle (angle m_50, radius m_64, height m_60) around the
// car's eye point, snapped onto the ground, and looks at the car; the shot's pose goes to `out`.
void C_vt_003A94FC::Update(CCamOut *out, float dt)
{
    m_50 += m_58 * (m_5c * dt);
    CFollowCar *car = (CFollowCar *)g_slotCars[m_slot].car;
    CFollowLive *live = car->m_live;
    CVec4 eye;
    SubjectEye((CShotSubject *)car, &eye);
    float &y = eye.y;                   // h16a: raised in place through a reference
    float h = MinF(live->m_pos.y - y, krChaseLargestHeight - m_60);
    Mat().row[3].v = live->m_pos.v;
    y += h;
    Mat().row[3].y = y;
    float rad = m_50 * g_k3A1248;
    CVec4 off;
    off.x = Sin(rad);
    off.y = Cos(rad);
    off = off * m_64;
    CVec4 p;
    p.x = off.x;
    p.y = m_60;
    p.z = off.y;
    CMatrix pose;
    pose.row[3] = TransformPoint(Mat(), p);
    pose.row[3].y -= 1.0f;
    pose.row[3] = SnapToGroundShort(&pose.row[3], m_stream);
    pose.row[3].y += 1.0f;
    CVec4 at;
    at.v = live->m_pos.v;
    at.y = m_68 + at.y;
    CVec4 d;
    d = Vec4Sub(at, pose.row[3]);
    d.Normalise();
    CMatrix m = LookBasisCall(d, g_camUp);
    m.row[3] = pose.row[3];
    CMatrix r = m;
    pose = r;
    CQuatPos &shot = out->Pose();
    GetQuatOf(shot.rot, pose);
    shot.pos.v = r.row[3].v;
    out->m_10 = 60.0f;
    Place((CCamPath *)out, (int)out->m_40, p.Length() - car->m_radius, m_stream);
}
