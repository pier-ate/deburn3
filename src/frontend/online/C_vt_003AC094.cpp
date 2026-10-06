// Online option-list screen C_vt_003AC094 (config/tu_split.csv tu 269, 0xAE320-0xAF4D0,
// .CRT$XCU segment 254: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/maths.h"
#include "frontend/online/screens_C_vt_003AC094.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "camera/cartables.h"
#include "frontend/fecommon.h"
#include "frontend/fetext.h"
#include "frontend/C_vt_003ABEE4.h"

// The caption text ids (0x3EB058, initialised data).
static int s_captionIds[15] = { 0x4b0, 0x4b1, 0x4b4, 0x4ba, 0x4bc, 0x4be, 0x4bf, 0x4c5,
                                0x4c6, 0x4c7, 0x4ca, 0x4cc, 0x4cf, 0x4d5, 0x4d7 };

extern const int g_carTextIds[];        // 0x0039FFB8 (.rdata: text id per car)
extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)

// Formats a signed number with the thousands separator (the game shares this tail between the cases).
// A macro: inline_depth(0) below (WStrCpy out of line) would also keep a helper function out of line.
#define FORMAT_SIGNED(dst, val)                     do {                                                UTF16 *p_ = (dst);                              int v_ = (val);                                 if (v_ < 0) {                                       *p_++ = g_minusSign;                            v_ = -v_;                                   }                                               IntToWStr(p_, v_, 1, g_thousandSep);        } while (0)

#pragma inline_depth(0)             // the game calls WStrCpy (0x1B2DF0) out of line here
// FUNCTION: 0x000aee30 (NONMATCHING structure and every case body match except register roles: with IntToWStr's real convention (value=ECX) we get this=ECX/index=EAX (game this=EAX/index=ECX) and the bank/table loads of cases 9, 11 are ordered bank-first; with a value=EDX stand-in the roles matched; tried: macro vs forceinline helper, unsigned value, bank local, inline_depth(0) for the out-of-line WStrCpy)
// Writes the text of option `index` into dst: with flag 0 its caption, otherwise its current value
// (this = EAX, index = ECX under LTCG).
bool COnlineScreen3AC094::Func_AEE30(int index, UTF16 *dst, int flag)
{
    if (flag == 0) {
        const UTF16 *text = g_textBank->strings[s_captionIds[index]];
        if (text) {
            WStrCpy(dst, text);
        } else {
            dst[0] = '?';
            dst[1] = 0;
        }
        return true;
    }
    const UTF16 *text;
    switch (index) {
    case 0:
        FORMAT_SIGNED(dst, m_04);
        break;
    case 1:
        FormatMoney(dst, m_08);
        break;
    case 2:
        FORMAT_SIGNED(dst, m_10);
        break;
    case 3:
        FORMAT_SIGNED(dst, m_24);
        break;
    case 4:
        FORMAT_SIGNED(dst, m_28);
        break;
    case 5:
        FormatBankText(dst, m_30 + m_2c, 0xad);
        break;
    case 6:
        FORMAT_SIGNED(dst, m_34);
        break;
    case 7: {
        CgsID id = GetCarId(m_0c);
        if (id == 0)
            id = 0x5B55839B95EB4000ULL;
        int car = FindCarIndex(id);
        text = 0;
        if (car != -1) {
            int textId = car > -1 ? g_carTextIds[car] : 0x4EA;
            text = g_textBank->strings[textId];
        }
        if (!text)
            text = L"--";
        WStrCpy(dst, text);
        break;
    }
    case 8:
        if (m_14 > 0) {
            FormatDistanceText(dst, (float)m_14);
            break;
        }
        WStrCpy(dst, L"--");
        break;
    case 9:
        if (m_14 > 0 && m_18 > -1 && m_18 < 0x24) {
            CTextBank *bank = g_textBank;
            text = bank->strings[g_optionTextIds[m_18]];
            WStrNCpy(dst, text, 0x18);
            break;
        }
        WStrCpy(dst, L"--");
        break;
    case 10:
        if (m_1c > 0) {
            FormatDistanceText(dst, (float)m_1c);
            break;
        }
        WStrCpy(dst, L"--");
        break;
    case 11:
        if (m_1c > 0 && m_20 > -1 && m_20 < 0x43) {
            CTextBank *bank = g_textBank;
            text = bank->strings[g_carTextIds[m_20]];
            if (text) {
                WStrCpy(dst, text);
                break;
            }
        }
        WStrCpy(dst, L"--");
        break;
    case 12:
        FormatBankText(dst, m_38, 0x14);
        break;
    case 13:
        FORMAT_SIGNED(dst, m_3c);
        break;
    case 14:
        FormatCountText(dst, m_40);
        break;
    }
    return true;
}
#pragma inline_depth()

// FUNCTION: 0x000af380 ?UpdateList@COnlineScreen3AC094@@ (NONMATCHING the game's strength-reduced base pointer is the sprite array (+0xBE4, text at -0x384, other at -0x5D8) and its WStrCpy copy uses the dst-src offset form; ours bases on m_text and walks both; tried: baseline, sprite local first, three pointer walks, sprite-only walk)
// Fills the seven rows around the selected caption: the text, and a colour that fades with the
// distance from the middle row; rows outside the list are cleared.
void COnlineScreen3AC094::UpdateList()
{
    for (int i = 0; i < 7; i++) {
        int index = m_index + i - 3;
        if (index >= 0 && index < 15) {
            const UTF16 *text = g_textBank->strings[s_captionIds[index]];
            if (text) {
                WStrCpy(m_text[i], text);
            } else {
                m_text[i][0] = '?';
                m_text[i][1] = 0;
            }
            Func_AEE30(index, m_other[i], 1);
            CVec4 colour;
            colour.x = 1.0f;
            colour.y = 1.0f;
            colour.z = 1.0f;
            colour.w = 1.0f - AbsInt(i - 3) * g_fe_56F230;
            if (m_sprites[i])
                m_sprites[i]->colour = colour;
        } else {
            m_text[i][0] = 0;
            m_other[i][0] = 0;
            if (m_sprites[i]) {
                CVec4 colour;
                colour.x = 0.0f;
                colour.y = 0.0f;
                colour.z = 0.0f;
                colour.w = 0.0f;
                m_sprites[i]->colour = colour;
            }
        }
    }
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_fe_56F230;                                       // 0x0056f230
// ==== end datadefs ====
