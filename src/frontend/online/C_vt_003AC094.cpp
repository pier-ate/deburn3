// Online option-list screen C_vt_003AC094 (config/tu_split.csv tu 269, 0xAE320-0xAF4D0,
// .CRT$XCU segment 254: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/maths.h"
#include "frontend/online/screens_C_vt_003AC094.h"

// The caption text ids (0x3EB058, initialised data).
static int s_captionIds[15] = { 0x4b0, 0x4b1, 0x4b4, 0x4ba, 0x4bc, 0x4be, 0x4bf, 0x4c5,
                                0x4c6, 0x4c7, 0x4ca, 0x4cc, 0x4cf, 0x4d5, 0x4d7 };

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
