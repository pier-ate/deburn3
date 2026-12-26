// Language select screen C_vt_003AC034 (g_screenMgr+0x3200) (config/tu_split.csv tu 198,
// 0x77430-0x778CA, .CRT$XCU segment 190: headers H1 H2 H3 H5 H4 H6). Picks English, German or
// Spanish and loads that language's Data/Global??.bin (the text bank) and Data/Head??.bin.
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 203 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants203(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/feicons.h"
#include "frontend/screens/backgroundopen.h"
#include "frontend/screenload.h"
#include "cg1/wstring.h"
#include "input/options.h"
#include "gamemodes/statustable_aae48.h"

// A text bank file as loaded: a count and a table of string offsets, relocated in place.
struct CTextBankFile
{
    char                   pad[8];
    int                    count;       // +0x08
    const unsigned short **strings;     // +0x0C (file offsets until relocated)
};

#define g_textBankBuffer IN_OBJECT(g_game, 0x2e1fc, void **)  // 0x004D539C (g_game+0x2E1FC) buffer for Data/Global??.bin
#define g_headBankBuffer IN_OBJECT(g_game, 0x2e200, void **)  // 0x004D53A0 (g_game+0x2E200) buffer for Data/Head??.bin
#include "game/eventrequest.h"          // g_eventRequest.m_176 (0x463C66)

enum { TEXT_LANGUAGE_PROMPT = 0x97C };

// FUNCTION: 0x00077430
bool CB3Game::SetTextBank(void *data)
{
    CTextBankFile *bank = (CTextBankFile *)data;
    *(CTextBankFile **)((char *)this + 0x2E18C) = bank;
    bank->strings = (const unsigned short **)((char *)bank->strings + (int)bank);
    for (int i = 0; i < bank->count; i++) {
        if (bank->strings[i])
            bank->strings[i] = (const unsigned short *)((char *)bank->strings[i] + (int)bank);
    }
    return true;
}

// FUNCTION: 0x00077470
bool CB3Game::SetHeadBank(void *data)
{
    CTextBankFile *bank = (CTextBankFile *)data;
    *(CTextBankFile **)((char *)this + 0x2E190) = bank;
    bank->strings = (const unsigned short **)((char *)bank->strings + (int)bank);
    for (int i = 0; i < bank->count; i++) {
        if (bank->strings[i])
            bank->strings[i] = (const unsigned short *)((char *)bank->strings[i] + (int)bank);
    }
    return true;
}

// FUNCTION: 0x000774b0
// h17d 14 -> MATCH: the game expands the whole of CB3BackgroundComponent::Open (0xB9620) here with mode 3, so its body
// is used (backgroundopen.h), not a copy of the taken case. The dead cases give the 16-byte frame (the dead `pad` local is
// gone) and the registers, and the sizes are the widget's 0x56FD58 / 0x56FDE8 (0x775F5, 0x77603), not this file's
// kScreenWidth / kScreenHeight. Earlier notes: (esc627 25 -> 14: OpenBackdrop stores m_64 first (the game's `mov byte [0x54ff94],dl` precedes m_active; Open 0xB9620 itself keeps m_64 after m_style); left: the layer base in EDI and l2's shl next to its lea (game: base EDX, l2 EDI, shl just before the 0x10 store); tried esc627: texId before m_64 25, texId after m_68 14, l2 before l1 14, flag read into a local before texId 25, l1/l2 from the layer local 63. Older: (score 80): the frame is `and esp,-16` now, but the game's is 0x28 bytes and ours 0x18, and `initial` is a stack slot in the game ([esp+0x14], used after the inlined OpenBackdrop) where ours keeps it in EDI; the dead CVec4 `pad` (kept only for the 16-byte frame) is the probe that gave the alignment; tried: CONV_ALIGN_OBJ, CONV_ALIGN_NEED (no change, 81), dead CVec4 (80), two dead CVec4 / CVec4+CVec2 / CVec4 in a block (80), SetupRect stand-in as realign16 (CVec4 local in the stand-in, no change); suspect: the game's extra 0x10 is a live CVec2/CVec4 slot from the inlined SetupRect call setup (size/pivot/anchor) that LTCG keeps for the 16-class SetupRect; best score 80; esc371: 80 -> 43 by writing OpenBackdrop in Open 0xB9620's own form (layer, l1 = layer + 1, l2 = layer + 2 read first, texId read after m_0B): the two hoisted index LEAs take ESI/EDI, so `initial` spills to [esp+0x14] and the frame becomes the game's 0x28 (the dead CVec4 is still needed for and esp,-16: 41 without); 43 -> 25 by escaping g_textBankBuffer/g_headBankBuffer in the driver (g_game fields, FIELD-OF-ADDR-TAKEN: the tail loads now stay below the this stores); left: texId in EDI and l2 in EDX/its store early (game texId ECX, l2 EDI stored after l1's LEA); tried esc371: l2 before l1, texId first/after m_style (25), texId inline in the Alloc call (68: initial back in EDI), a forceinline switch helper writing *initial (80))
// f7d (14, unchanged), all in OpenBackdrop: texId after m_64 / after m_active 14, before or after `layer` 25; no l1/l2
// locals (layer + 2 / w->m_layer + 2 inline) 63-65; l2 from `layer`, an unsigned l2, a `layers` base local, a
// `top = m_layers + l2` pointer 14; l2 = l1 + 1 65; l1 from `layer` 63; two `int *` mode pointers 36. (0x72600's fix,
// lo/hi read from g_widgetMgr.m_w0000.m_layer itself, is this function's form already.)
// f38l (14, unchanged): declaration-order sweeps of OpenBackdrop's first statements, 150 variants: texId at each of 7
// positions x l1/l2 order x a `layers` base local at 8 positions (14 only without the local and texId after m_64;
// else 24-34), all six orders of layer / l1 / l2, no `layer` local (Alloc reads the member), the three after the flag
// stores: nothing below 14 (build/agent_f38l/s774b0_a.py, s774b0_b.py). In ours one of texId / the layer base always
// takes EDI and l2 a scratch register with its shl next to the lea; the game gives EDI to l2 and shifts it late.
// Becomes the current screen and asks for a language, starting on the console's.
bool C_vt_003AC034::Activate()
{
    SetCurrentScreen(this);
    g_frontEnd.Func_154A0();
    WStrCpy(m_title, g_textBank->strings[TEXT_LANGUAGE_PROMPT]);

    g_language = GetGameLanguage();
    int initial;
    switch (g_language) {
    case 0:
        initial = 6;
        break;
    case 10:
        initial = 7;
        break;
    case 5:
        initial = 8;
        break;
    case 11:
        initial = 9;
        break;
    default:
        initial = 6;
        break;
    }

    OpenBackground(&g_widgetMgr.m_w0000, 3);
    g_widgetMgr.m_w0E70.SetPrompt(8, m_title, initial, false);
    g_widgetMgr.m_w0D80.Func_D4700(4, 15);
    m_chosen = false;
    m_state = 1;
    m_globalBuf = g_textBankBuffer;
    m_headBuf = g_headBankBuffer;
    return true;
}

// FUNCTION: 0x000776d0  (h2l MATCH 57 -> 0: `m_chosen = true` in each of the three language arms. The arms are merged after
// register allocation, but the constant is counted three times before that, which puts it in EBX for the whole function.
// SUPERSEDED history: the game keeps the constant 1 in EBX (saved) for m_chosen, Poll's accept, g_fe_463C66, g_feFade.m_result and the sound flag; otherwise identical; p64: probe shows a use of 1 in the ENTRY block (after the phase check, before the m_chosen test) pins EBX for the whole function; 8 uses in the arms alone never gave a register; the game has some entry-block use of 1 that is not a visible store/compare; tried: extra duplicate uses (counted, no effect), probe entry store pins it but is not faithful; sv74_07: harness SS_D5AD0 Release stand-in reads this from [esp+4] (ours `push this`, game `mov ecx`), PIN_METHOD did not fix it, a stand-in using ECX before its call is the next step; the inlined PlayFeStartSound's m_started store and loop=true push are EBX uses too; hk3_24: bool accept=true local at top for Poll and m_chosen (same 60), named bool one (60), Release stand-in storing this before its clobber (89, worse, reverted); esc341: the 89 was the Release stand-in going to an LTCG register (ESI) once `this` was used before its call; headdu.drv's own Release forwarding to the pinned CSsPinned::Touch gives the game's `mov ecx,0x550CB0` (60 -> 57); the EBX constant is the only difference left; best score 57)
// f9d: both sides have the same six uses of 1 (Poll's push, m_chosen, 0x463C66, 0x557A68, the sound's started
// flag and its loop push); the game's `mov ebx,1` sits at the END of the m_chosen test block (after `test al,al`
// and the pushes), i.e. hoisted to the uses' common dominator, not placed for a use in that block. A compare with 1
// in the test pins EBX but changes the test itself: `m_chosen != true` / `< 1` / `!(>= 1)` 16 (`cmp al,bl; je`),
// `(m_chosen & 1) == 0` 13 (`test bl,al`), `== false` 57, `^ true` 81, `1 - m_chosen` 71, Poll(0, !m_chosen) 57.
// None kept: the game's test is `test al,al`.
// f42i (57, no change; 19 variants): f42d's "assignment value as an argument" forms do not give the register:
// `g_feFade.m_result = g_fe_463C66 = true` (both directions), `Poll(0, accept = true)` + `m_chosen = accept`, the sound's
// `loop = m_started = true` (57) / `Play(.., m_started = true, ..)` (60); the exit block as a forceinline helper
// with an int / bool result parameter, the sound taking the same bool, one bool / int local feeding all six uses
// (57); the test as a switch on m_chosen (57-65), `m_chosen = !chosen` on a copy, a goto (57).
void C_vt_003AC034::Slot0()
{
    const char *globalName;
    const char *headName;

    if (g_feFade.m_phase != 5)
        return;

    if (!m_chosen) {
        switch (g_widgetMgr.m_w0E70.Poll(0, true)) {
        case 6:
            globalName = "Data/GlobalEn.bin";
            headName = "Data/HeadEn.bin";
            g_language = 0;
            m_chosen = true;
            break;
        case 7:
            globalName = "Data/GlobalDu.bin";
            headName = "Data/HeadDu.bin";
            g_language = 10;
            m_chosen = true;
            break;
        case 8:
            globalName = "Data/GlobalSp.bin";
            headName = "Data/HeadSp.bin";
            g_language = 5;
            m_chosen = true;
            break;
        default:
            return;
        }
        UpdateNumberSeparators();
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
    }

    switch (m_state) {
    case 1:
    case 0x18:
        if (m_globalBuf) {
            g_loadQueue.Load(globalName, &m_globalLoaded, m_globalBuf, g_statusTable.m_rec014.size);
            g_loadQueue.Load(headName, &m_headLoaded, m_headBuf, g_statusTable.m_rec024.size);
            m_state = 2;
        }
        break;
    case 2:
        if (m_globalLoaded && m_headLoaded) {
            g_game.SetTextBank(m_globalBuf);
            g_game.SetHeadBank(m_headBuf);
            m_state = 0x17;
            g_feFade.m_pad = g_game.input.m_b38;
            g_eventRequest.m_176 = true;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        }
        break;
    }
}

// FUNCTION: 0x000778c0
void C_vt_003AC034::Slot1()
{
    m_state = 0x18;
}
