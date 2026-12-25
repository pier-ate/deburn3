// Harness driver for src/vehicle/playercarrumble.cpp. Call sites shaped like the originals.
// HARNESS-LINK: /d2:"-inlT57 -inlfcsw20" /FORCE:UNRESOLVED
// (esc193: near the game's inliner thresholds, so TransformPoint 0x13CA0 is called out of line in 0x11AEF0 and
// 0x11D460 as in the game; -inlT56 also out-lines CVec4::Length in 0x11A330, which the game expands: T57 keeps it.)
#include "common/pin.h"
// .rdata const objects at their original addresses (core/rdataconst.h)
extern const float g_k39B2B0 = 0.35f;
extern const float g_k3A69B4 = 0.2f;
extern const float g_k39B264 = -0.7f;
extern const float g_k39B260 = -0.9f;
extern const float g_k39B258 = -1.5f;
extern const float g_k384208 = 1.5258789e-05f;
extern const float g_k3A69C4 = 0.1f;
extern const float g_k3A69C0 = 0.9f;
extern const float g_k3A55F8 = 0.75f;
#define CPlayerCar CPlayerCarRaceView
#include "hud/racestate.h"
#undef CPlayerCar
#include "vehicle/playercar.h"
#include "game/eventrequest.h"
#include "net/netsession_min.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/vtcar.h"
#include "gamemodes/modes007.h"
#include "audio/soundmgr.h"
#include "score/scoreshadow.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "vehicle/netsnapshot.h"

// CNetSession embeds a polymorphic CLobbyClient: raw storage (no constructor, no vtable).
extern "C" char g_netSessionStorage[0x31000];
char g_netSessionStorage[0x31000];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CB3Game g_game;                            // 0x004A71A0
CSnapSession *g_session;                    // 0x004D5370
char g_modeA[0x74], g_modeB[0x74];          // 0x004D4FFC, 0x004D5070 (game-mode objects inside g_game; p544 0x11D460)
CSfxPlayer g_sfx;                           // 0x00411560
float g_hevyTuning[3] = { 0.0007f, 0.0006f, 0.0004f };      // 0x0041A4EC
CTuningBank g_tuningBank;                   // 0x00478A50
CWorldStream g_worldStreams[4];             // 0x007397C8
float       g_frameTime;                    // 0x0060EA1C
float       g_5A8070;                       // 0x005A8070
char        g_contactLock;                  // 0x00478A30
CVec4       g_va, g_vb;
CVehicleTuning *g_tuning;
int         g_netStampLead8 = -1;           // 0x003EBDC0
bool        g_netClockFlag;                 // 0x004A1D8C
int g_60EA24;                               // 0x0060EA24
float g_audio3EBFD0 = 1.0f;                 // 0x003EBFD0
CCarMgr g_carMgr;                           // 0x0064B310
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_audio3EBFD0
// esc316: g_60EA24 escaped again: 0x60EA24 is g_raceClock.m_newRate (CRaceClock +0x24 at 0x60EA00), a field of an
// object whose address the game takes (the esc310 rule); un-escaped, 0x119C00 went 1 -> 9.
void *volatile harness_escape_pcr[] = { &g_carMgr, &g_game, &g_session, &g_sfx, &g_netStampLead8, &g_netClockFlag, &g_60EA24 };
// esc690 (tools/escadd.py --each, 121 symbols): g_frameTime escapes as in the whole-program link (0x11F890
// 123 -> 91, 0x123FD0 1086 -> 1080, 0x11ECF0 786 -> 770, nothing lost). Must stay unescaped: g_k39B2B0,
// g_k3A69B4, g_audio3EBFD0 (each loses a MATCH), g_contactLock (0x11BC60 17 -> 36).
void *volatile g_escPcr690[] = { &g_frameTime };
bool (*volatile g_contactCb)(CMeshItem *, CVtCar *) = PlayerContactCallback;     // virtual/callback (0x11BBE0)
char g_racers[0x27E0 * 2];                  // 0x0073A1D0
int g_pcSink;
int g_tuneSink;
CMatrix g_lookOut;
static __declspec(noinline) void LookCalls() { g_lookOut = LookAt(g_va, g_vb); }

// 0x118E10, 0x118E30 and 0x11A470 have no direct callers (virtual): pin them.
typedef void (CVehicle::*PFN_v)();
typedef void (CVehicle::*PFN_vii)(int, int);
PIN_METHOD(CVehicle, MarkRacerFlag, PFN_v);
PIN_METHOD(CVehicle, Func_118E30, PFN_vii);
PIN_METHOD(CVehicle, ClearTarget, PFN_v);
typedef void (CVehicle::*PFN_vi)(int);
PIN_METHOD(CVehicle, Func_11A330, PFN_vi);      // virtual slot 0 of C_vt_003B1120
PIN_FUNC(AcquireTuning);
PIN_METHOD(CVehicle, Func_119C00, PFN_v);
typedef bool (CVehicle::*PFN_irs)(void *);
PIN_METHOD(CVehicle, InitRacerSlot, PFN_irs);
// esc448: 0x11BE50 keeps plain thiscall (this=ECX) at all three game call sites: pin it.
// esc680: no pin needed, it is the car base's own virtual slot 0 (CCarSlot9Base::Func_11BE50).
typedef void (CPlayerCar::*PFN_pc_i)(int);
// 0x123000 is slot 0 of C_vt_003B1188 (address-taken: this=ECX, dt pushed); ours had moved it to EDI.
void (CVehicle::*volatile harness_pin_crashparts)(float) = &CVehicle::CrashStep;   // (PIN_METHOD's name would make the TARGET substring ambiguous)

extern "C" __declspec(dllexport) void HarnessEntry(CVehicle *car, CListCursor *cursor, int n)
{
    // 0x119E74: mov esi,0x572980; call 0x1176F0
    ResetPeerStates(&g_netSession);
    // 0x11F0AB / 0x11F0E2: lea eax,[ebx+0x1448]; call
    if (n > 1)
        cursor->Next();
    if (n > 2)
        cursor->Prev();
    // 0x104C7F: mov ecx,[esi+0x13F8]; mov edi,0x478A50; call 0x11A8B0
    g_tuningBank.Release(car->m_tuning);
    // 0x10F644: mov eax,esi; call 0x11FC10
    car->Refresh();
    // 0x104C2D: movaps xmm0,...; addps; lea eax,[esp+0x20]; mov ecx,esi; call 0x120470
    CVec4 t = Vec4Add(g_va, g_vb);
    car->SetVelocityRatios(t);
    if (PointsClose(&g_va, &g_vb))         // 0x11AD5E: lea eax,[ebp-0x40]; lea ecx,[ebp-0x60]
        g_pcSink++;
    car->ResetNetState();                  // 0x110295: mov eax,esi; call 0x117730
    car->Func_11C720();
    LookCalls();
    car->InitRacerSlot(&g_racers[n]);      // virtual (0x1177B0), pinned below
    car->ClipVelocity();                   // 0x11DA4E: mov eax,ebx; call 0x11F800
    car->Func_119C90();                    // 0x1941A3: this=EAX
}

// 0x11A9AE: mov ebx,esi; call 0x1203A0.
// 0x11A91B: AcquireTuning from its own unaligned entry (R11: no CVec4 above it).
extern "C" __declspec(dllexport) void HarnessEntryAcq(CVehicle *car)
{
    g_tuneSink += (int)AcquireTuning((CVehicleTuning *)&g_tuningBank, car);
}

extern "C" __declspec(dllexport) void HarnessEntry2(CVehicle *car)
{
    car->Func_1203A0();
}

// 0x119F40: this=ESI (callers 0x110370 / 0x110764: lea esi,[ebp+0xc4380]; loop over 0x20 slots of 0x780).
struct CRumbleSlot;
void ResetRumbleSlot(CRumbleSlot *s);
struct CRumbleHead { int m_0; char *m_4; char *m_8; };
CRumbleHead g_rumbleHead;                   // 0x005A3AA0
char g_rumblePoolA[0x1800];                 // 0x005A3AB0
char g_rumblePoolB[0x10];                   // 0x005A52B0
void *volatile harness_escape_rumble[] = { &g_rumbleHead, g_rumblePoolA, g_rumblePoolB };
extern "C" __declspec(dllexport) void HarnessEntry3(char *base)
{
    for (int i = 0; i < 0x20; i++)
        ResetRumbleSlot((CRumbleSlot *)(base + 0xc4380 + i * 0x780));
}

// 0x1121F0 / 0x112E70: car in EAX, impulse in EDI, point on the stack.
#include "vehicle/carentity.h"
// s3x: two callers with vectors of their own, as in the game, so that the function needs no CONV_STACK_ASM(point); the pin
// let the callers' vectors escape and moved 0x112E70's stack slots.
CVec4 g_impA, g_impB;
extern "C" __declspec(dllexport) void HarnessEntry4(CCarEntity *car, float f)
{
    CVec4 n = g_impA * f;
    CVec4 pos = g_impB;
    pos.y = f;
    car->ApplyImpulseCapped(n, pos);
}
extern "C" __declspec(dllexport) void HarnessEntry4i(CCarEntity *carA, CCarEntity *carB, float f, const CVec4 *at)
{
    CVec4 push = g_impA * f;
    carA->ApplyImpulseCapped(push, *at);
    push = g_impB * f;
    carB->ApplyImpulseCapped(push, *at);
}

// 0x1178xx (slot 0 of C_vt_003B1160): this=ECX, dt bits pushed (ret 4); p564 promoted draft.
extern "C" __declspec(dllexport) void HarnessEntry4b(CPlayerCar *car, int dtBits)
{
    ((CCarSlot9Base *)car)->CCarSlot9Base::Func_11BE50(dtBits);
}

// 0x117870 slot 0 of C_vt_003B1160 (virtual-only in the game): this=ECX, dt bits pushed (ret 4); p565 promoted draft.
void __fastcall Mvp_PlayerCarUpdate_117870(CPlayerCar *car, int, int arg);
// w43b: with the real rumble tail LTCG picked its own convention (car in EDI, arg in EAX): pinned to the game's (this=ECX, arg pushed).
void *volatile harness_pin_updatecar = (void *)&Mvp_PlayerCarUpdate_117870;   // (not PIN_FUNC: the name would contain the TARGET substring)
extern "C" __declspec(dllexport) void HarnessEntry4c(CPlayerCar *car, int dtBits)
{
    Mvp_PlayerCarUpdate_117870(car, 0, dtBits);
}

// 0x11FFA0 (not decompiled) calls 0x1202A0: mov eax,esi; mov ecx,type.
extern "C" __declspec(dllexport) void HarnessEntry5(CVehicle *car, int type)
{
    car->Func_1202A0(type);
}

// 0x1204C0: this=EAX, t=XMM0 (callers 0x25656, 0x104AF4, ...).
float g_t1204C0;
extern "C" __declspec(dllexport) void HarnessEntry6(CVehicle *car)
{
    car->Func_1204C0(g_t1204C0);
}

// 0x1206D0: car=EDX, force=ECX, point=ESI (caller 0x11B904).
struct CCarForceView;
void ApplyForceCapped(CCarForceView *car, const CVec4 &point, const CVec4 &force);
extern "C" __declspec(dllexport) void HarnessEntry7(CCarForceView *car)
{
    ApplyForceCapped(car, g_impB, g_impA);
}

#include "race/placement.h"
// 0x118A24 / 0x166EFB: mov edi,[packed]; lea eax,[slot]; call 0x117520 (two callers: stays out of line).
unsigned g_packedA, g_packedB;
CQuat g_quatOutA, g_quatOutB;
extern "C" __declspec(dllexport) void HarnessEntry8()
{
    g_quatOutA = UnpackQuat(g_packedA);
}
extern "C" __declspec(dllexport) void HarnessEntry9()
{
    g_quatOutB = UnpackQuat(g_packedB);
}

// 0x118E60 copies the block at +0x300: lea ecx,[edi+0x300]; lea eax,[esi+0x300]; call 0x119A10.
#include "vehicle/carstate.h"
extern "C" __declspec(dllexport) void HarnessEntry10(CVehicle *dst, CVehicle *src)
{
    *(CCarStateBlock *)((char *)dst + 0x300) = *(CCarStateBlock *)((char *)src + 0x300);
}

// ---- p227_veh ----
float g_rumbleAnchorPad = 0.5f;             // 0x003EBF5C
int   g_3EBF60 = -1;                        // 0x003EBF60
CVehicleTuning g_vehicleTuning[6];          // 0x00478A50
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));         // 0x003F8110
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));         // 0x003F8120
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));         // 0x003F8130
CVec4 g_vecOrigin;                          // 0x004A1F70
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_3EBF60
void *volatile harness_escape_p227[] = { g_vehicleTuning, &g_game.crashSetup2P };

typedef int (CVehicle::*PFN_i)();
PIN_METHOD(CVehicle, Func_11AEF0, PFN_i);       // w4c: this=ECX at both game call sites (0x11C490, 0x11D460)
// 0x11A490: virtual slot 4 of C_vt_003B1120 (no direct callers): pinned.
PIN_METHOD(CVehicle, Func_11A490, PFN_v);
// 0x109EA0 keeps the standard this=ECX at all three game call sites (0x1073CF, 0x11A706, 0x122F81; one is in
// another TU): esc681: it is the base's own virtual slot 4 (CVehicleBaseView::Func_109EA0), no pin needed.

// 0x11A8F0: callers 0x1049A9 / 0x10EDFE (this=ECX, one stack argument).
int g_p227Sink;
// esc681: no pin needed, it is the car base's own virtual slot 6 (CCarSlot9Base::Func_11A8F0).
extern "C" __declspec(dllexport) void HarnessEntry11(CPlayerCar *car, CPlayerInput *in)
{
    g_p227Sink += ((CCarSlot9Base *)car)->CCarSlot9Base::Func_11A8F0(in);
}

// 0x11C490: caller 0x10F273 (mov edi,ebx; two pushes).
extern "C" __declspec(dllexport) void HarnessEntry12(CPlayerCar *car, int a, int b)
{
    car->Func_11C490(a, b);
}

// ---- p236_veh: 0x117240 PackQuat (caller 0x11865E in 0x118410: lea edx,[esp+0x20]; push edx) ----
CQuat g_packIn;
unsigned g_packOut;
extern "C" __declspec(dllexport) void HarnessEntry40()
{
    CQuat q = g_packIn;
    g_packOut = PackQuat(&q);
}

// 0x11C249 / 0x11C709 (in 0x11BE50 / 0x11C490): mov esi,ebx; call 0x11FFA0.
extern "C" __declspec(dllexport) void HarnessEntry41(CVehicle *car)
{
    car->Func_11FFA0();
}

// ---- p236_veh: 0x11AC30 (caller 0x11AEF0, aligned frame: car=EAX, tri/surface/acc pushed, ret 0xC) ----
struct CContactTri;
struct CContactAccum;
void __stdcall AddContactTriangle(CVehicle *car, const CContactTri *tri, unsigned short surface, CContactAccum *acc);
extern "C" __declspec(dllexport) void HarnessEntry43(CVehicle *car, const CContactTri *tri, unsigned short surface, CContactAccum *acc)
{
    CVec4 pad;
    g_pcSink = (int)&pad;
    AddContactTriangle(car, tri, surface, acc);
}

// 0x11F890 (this=EDI, a and b on the stack, ret 8): callers 0x106348 (0, 0), 0x18D928 (flag, 0), 0x11FF15 / 0x11130C.
extern "C" __declspec(dllexport) bool HarnessEntry44(CVehicle *car, bool a, int b)
{
    return car->Func_11F890(a, b);
}

// ---- p301_vehi: 0x117F90 (virtual slot 9 of C_vt_003B1160, no direct callers): pinned.
PIN_METHOD(CVehicle, Func_117F90, PFN_v);
// ---- p429_mix: 0x119D60 (virtual slot 8 of C_vt_003B1160, no direct callers): pinned.
typedef void (CVehicle::*PFN_v429)(int);
PIN_METHOD(CVehicle, Func_119D60, PFN_v429);

// 0x118410 (caller 0x11BEEC in 0x11BE50: push ebx; call): the car on the stack, ret 4.
class CCtlCarView;
void __stdcall UpdatePlayerControls(CCtlCarView *car);
extern "C" __declspec(dllexport) void HarnessEntry61(CCtlCarView *car)
{
    UpdatePlayerControls(car);
}

// 0x11BE40: virtual slot 4 of C_vt_003B1160 (no direct callers): pinned.
void __fastcall PlayerCar_GatherCrashContacts(CVehicle *car);
PIN_FUNC(PlayerCar_GatherCrashContacts);

// 0x123790 (caller 0x123CEF in 0x1239C0: car=ESI, four pushed pointers, ret 0x10).
CVec4 g_cwrTop[6], g_cwrBot[6];
int g_cwrSink;
extern "C" __declspec(dllexport) void HarnessEntry62(CVehicle *car, int n)
{
    for (int w = 0; w < n; w++) {
        int idx;
        float dist;
        if (car->CastWheelRay(&g_cwrTop[w], &g_cwrBot[w], &idx, &dist))
            g_cwrSink += idx + (int)dist;
    }
}
// 0x104E1B / 0x10F762 / 0x117FC5 / 0x1183FF: mov ecx,car; call 0x11ECF0.
extern "C" __declspec(dllexport) void HarnessEntry64(CPlayerCar *car)
{
    ((CCarSlot9Base *)car)->CCarSlot9Base::Slot9();
}
// 0x11D460 (the only caller of 0x11C7C0, p523): push dt; push car; call 0x11C7C0.
volatile float g_tyreDt;
void *volatile g_pinTyre = (void *)&CPlayerCar_TyreBicycle;     // (not PIN_FUNC: its name makes the map symbol ambiguous) all-stack __stdcall in the game (0x11D460 is its only caller)
extern "C" __declspec(dllexport) void HarnessEntry65(CVehicle *car)
{
    CPlayerCar_TyreBicycle(car, g_tyreDt);
}
// A second call site keeps 0x123790 out of line (one caller in the game, but too big to inline there).
extern "C" __declspec(dllexport) void HarnessEntry63(CVehicle *car)
{
    int idx;
    float dist;
    if (car->CastWheelRay(&g_cwrTop[0], &g_cwrBot[0], &idx, &dist))
        g_cwrSink = idx;
}
