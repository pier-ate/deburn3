#include "common/align.h"
// Stand-in callees for src/app/oneplayerstage.cpp, shaped for the originals' conventions.
#include "core/conv.h"
#include "common/pin.h"
#include "app/racetask.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/viewcamera.h"
#include "app/feloader.h"

static void (*volatile g_op)();
static volatile int g_sink;

CGraphicsManager g_graphicsManager;
CB3World       g_world;

// The inline function of src/hud/hudmanager.cpp, with this file's krScreenRight and krScreenBottomY.
#include "core/consts/screen.h"
#include "core/rdataconst.h"
extern inline void CB3HUDManager::SetFullScreenArea()
{
    players[0].rectMin.x = kThirty;
    players[0].rectMin.y = krBottomMargin;
    players[0].rectMax.x = krScreenRight;
    players[0].rectMax.y = krScreenBottomY;
}

// 0x17450: this=ECX (copied to ESI), returns AL.
bool CStageBase::Prepare()                // the base's own virtual slot 1 (esc681): no pin needed
{
    g_op();
    g_sink = reset;
    g_op();
    return g_sink + (int)mode != 0;
}

// 0x2F380 CGraphicsManager::SetView: this=EDI, view on the stack, ret 4.
static int g_viewTab[8];
void CGraphicsManager::SetView(int view)
{
    CONV_STACK(view);
    int *p = &g_viewTab[g_sink];
    g_op();
    p[0] = (int)this;
    g_op();
    p[1] = m_shapeParticleVS;
    m_trailVS = (DWORD)p;
}

// 0x3D9E0 CGraphicsManager::StartView: this=ESI, pass=EDI (both arrive directly).
void CGraphicsManager::StartView(int pass)
{
    g_op();
    if (pass == 0) {
        g_sink = m_trailPS;
        g_op();
    }
    m_screenBlurPS = m_trailVS;
    g_op();
    g_sink = pass + m_screenBlurPS2;
}

// 0x1C8A60 CViewCamera::Update: this=EDI.
static volatile int g_camN;
void CViewCamera::Update()
{
    ALIGN_NEED();
    for (int i = 0; i < g_camN; i++) {
        g_op();
        g_viewTab[i] = (int)m_target;
    }
    m_fov = m_aspect;
}

// 0x179FD0 UpdateBoostEffects: racers=EAX, camera=EBX, view on the stack.
void SetupBoostFx(const CViewCamera *boostView, CRacer *racers, SBlurView *fx)
{
    CViewCamera *camera = (CViewCamera *)boostView;
    int *view = (int *)fx;
    CONV_STACK(view);
    ALIGN_NEED();
    g_sink = (int)racers;
    for (int i = 0; i < g_sink; i++)
        for (int j = 0; j < g_sink; j++)
            g_op();
    g_sink = (int)camera->m_target;
    camera->m_fov = 1.0f;
    view[0] = 0;
}

// 0x1AE2A0 CB3World::RenderOneView: this=ESI.
static volatile int g_entSink;
void CB3World::RenderOneView()
{
    ALIGN_NEED();
    g_op();
    g_entSink = (int)this;
    g_op();
    g_entSink = *(int *)this;
}

void Begin2D() { g_op(); }
void End2D() { g_op(); g_sink++; }
void Flush2D() { g_op(); g_2dBatchCount = 0; }
// 0x1C82E0 Set2DMode: mode=ESI (esc230: HudFlush is a __forceinline view of it, hud/hudwidget.h).
void Set2DMode(int mode)
{
    g_op();
    g_sink = mode;
    g_op();
    g_viewTab[mode] = 0;
}
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (2nd argument of a pinned __fastcall sink), size on the stack.
#include "cg1/unicode.h"
#include "cg1/fenode.h"
static void *volatile g_utfEscape;
static void __fastcall Utf8Sink(int a, const char *src) { g_sink = *src + a; }
PIN_FUNC(Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_utfEscape = dst;
    Utf8Sink(1, src);
    g_op();
    g_sink = size;
}
// 0x1C1250 DrawFontString: stdcall, ret 0x18.
void __stdcall DrawFontString(CFont *font, const wchar_t *text, float x, float y, float size, const float *colour)
{
    ALIGN_NEED();
    g_sink = (int)font + (int)text + (int)x + (int)y + (int)size + (int)colour;
    g_op();
}
PIN_FUNC(DrawFontString);
#include <xmmintrin.h>
static __m128 g_vecSink;
// 0x1A1E0 DrawRaceMessages is real source now (p554); its callee stand-ins follow (ceil/_ftol2: oneplayerstage.crt.nogl.cpp).
#include "cg1/wstring.h"
#include "core/textbank.h"
UTF16 g_minusSign;                       // 0x003F7B0C
#ifndef B3_DRAWRACEMESSAGES_STANDIN
void *volatile g_msgEscape[] = { &g_textBank };   // esc284: g_minusSign unescaped (game R54 W0 A0)
#else
// Harnesses that call DrawRaceMessages without compiling oneplayerstage.cpp (C_vt_003A939C) define
// B3_DRAWRACEMESSAGES_STANDIN: they get the pre-p554 stand-in, and define g_textBank themselves.
void *volatile g_msgEscape[] = { &g_minusSign };
// 0x1A1E0: racer=EAX (copied to ESI).
void DrawRaceMessages(CRacer *racer)
{
    g_sink = (int)racer;
    g_op();
    g_sink = (int)racer + 1;
    g_op();
    g_sink = (int)racer + 2;
    __m128 v = _mm_set1_ps((float)g_sink);
    g_op();
    g_vecSink = _mm_add_ps(v, g_vecSink);
    racer = 0;
    for (int i = 0; i < g_sink; i++)
        g_sink += i;
}
#endif
// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits and separator on the stack (caller pops).
// esc366: value in its own sink (the SAME CB3OnlineLobbyPageStorage form); `g_sink += value` put value on the stack
// esc691: the real body (an extra case file including src/cg1/string/wstring.cpp, with WT_ITOW_REAL defined)
// alone was tried and rejected: DrawRaceMessages 0x1A1E0 180 -> 205 (ltcgfull 153; SetPromptText 0x5AA60 and
// the other stand-ins are part of that context).
#ifndef WT_ITOW_REAL
static int g_itowValue;
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_sink = (int)dst;
    g_itowValue = value;
    g_op();
    g_sink += minDigits + separator;
    return (UTF16 *)g_sink;
}
#endif
// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
static volatile float g_msgSinkF;
void CHudSprite::SetPromptText(CFont *font, const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, int a, int b, int c, float height, const wchar_t *text, int d, float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_sink = (int)font->baseline;
    g_sink += *text;
    g_op();
    g_msgSinkF = font->baseline;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_sink; i++)
        g_op();
}

// 0x535E0 CB3HUDManager::Update: this=EBX, dt on the stack (ret 4).
static volatile int g_hudN, g_hudM;
void CB3HUDManager::Update(float dt)
{
    for (int i = 0; i < g_hudN; i++)
        for (int j = 0; j < g_hudM; j++) {
            g_op();
            g_sink = i + j;
        }
    players[0].fade = dt;
    hudLayout = 0;
}
// 0x536C0 CB3HUDManager::Render: this=EBX.
void CB3HUDManager::Render()
{
    for (int i = 0; i < g_hudN; i++)
        for (int j = 0; j < g_hudM; j++) {
            g_op();
            g_sink = i + j;
        }
    hudLayout = 1;
    players[1].fade = 0.0f;
}

__declspec(naked) RwCamera *RwCameraEndUpdate(RwCamera *camera)
{
    __asm mov eax, [esp + 4]
    __asm ret
}

// CB3OnlineStage::GetNumLaps (0x1AF30) is defined in src/app/oneplayerstage.cpp.

// ---- p129_hot: CB3OnlineStage::Release (0x1ADF0) callees ----
#include "cg1/netclock.h"
#include "cg1/buddyclient.h"
static void *volatile g_wtEsc[8];
// 0x1B8D70: this on the stack, ret 4.
void CNetMsgPairTable::UnregisterAll() { CONV_STACK_THIS(); g_wtEsc[0] = this; g_op(); }
// 0x1B88F0: this=EAX.
void SNetMsgPair::Unregister() { g_wtEsc[1] = this; g_op(); }
// EA's non-LTCG buddy API (cdecl, pointer arguments escape).
extern "C" void BuddyApiPresenceDiff(BuddyApiRefT *ref, const char *password, const char *locale)
{ g_wtEsc[2] = ref; g_wtEsc[3] = (void *)password; g_wtEsc[4] = (void *)locale; g_op(); }
extern "C" void BuddyApiPresence(BuddyApiRefT *ref, int state, int info, void *user, int flags)
{ g_wtEsc[2] = ref; g_wtEsc[5] = user; g_sink = state + info + flags; g_op(); }
PIN_FUNC(BuddyApiPresenceDiff);
PIN_FUNC(BuddyApiPresence);

// ---- p134_app: CB3OnlineStage::Prepare callees ----
// 0xFEDF0 CNetSession::SortPlayerIds: this=ESI (used after calls, never written).
void CNetSession::SortPlayerIds()
{
    g_op();
    g_sink = m_numPlayers;
    g_op();
    g_sink += m_localPlayerId;
}
// 0xFCB90 CNetSession::PrepareSyncTime: this=EAX.
bool CNetSession::PrepareSyncTime() { g_wtEsc[6] = this; g_sink = m_numPlayers; g_op(); return true; }
