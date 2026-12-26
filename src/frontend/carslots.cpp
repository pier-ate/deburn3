// carslots. Part of loadscreen.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
// ---- the front-end icon sheet. In the game its start-up function comes before randomfloat.h's, and the table of the
// sizes behind frametime.h's constant (row 124 of config/xcu/header_profiles.csv).
#include "frontend/feiconuvs.h"
static __forceinline CFeUVRect IconRect(float u0, float v0, float u1, float v1)
{
    CFeUVRect r;
    r.uv0 = CVec2(u0, v0);
    r.uv1 = CVec2(u1, v1);
    return r;
}
CFeUVRect g_feIconUVs[21] = {                          // 0x005576B0 (from core/zerodata.cpp, q10x)
    IconRect(0.0f,         0.0f,        1.0f,         1.0f),
    IconRect(0.015625f,    0.59375f,    0.34375f,     0.9375f),
    IconRect(0.390625f,    0.59375f,    0.53125f,     0.9375f),
    IconRect(0.53125f,     0.59375f,    0.390625f,    0.9375f),
    IconRect(0.15625f,     0.03125f,    0.484375f,    0.46875f),
    IconRect(0.578125f,    0.5625f,     0.78125f,     0.96875f),
    IconRect(0.8125f,      0.53125f,    0.96875f,     0.96875f),
    IconRect(0.03125f,     0.0625f,     0.078125f,    0.4375f),
    IconRect(0.515625f,    0.03125f,    0.734375f,    0.46875f),
    IconRect(0.78125f,     0.03125f,    0.953125f,    0.46875f),
    IconRect(0.03125f,     0.03125f,    0.96875f,     0.96875f),
    IconRect(0.017578125f, 0.22265625f, 1.0f,         0.79296875f),
    IconRect(0.04296875f,  0.18359375f, 0.826171875f, 0.95703125f),
    IconRect(0.0625f,      0.6875f,     0.59375f,     0.96875f),
    IconRect(0.0625f,      0.96875f,    0.59375f,     0.6875f),
    IconRect(0.65625f,     0.65625f,    0.96875f,     0.96875f),
    IconRect(0.65625f,     0.96875f,    0.96875f,     0.65625f),
    IconRect(0.0f,         0.0f,        0.375f,       0.375f),
    IconRect(0.0f,         0.375f,      0.375f,       0.0f),
    IconRect(0.3125f,      0.0f,        0.5f,         0.65625f),
    IconRect(0.5f,         0.0f,        0.3125f,      0.65625f),
};
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
// 0x0038A180: width and height of 14 icons in pixels; nothing reads the table (its name is a guess).
extern const float krIconSizes[14][2] = {
    { 32.0f, 32.0f }, { 17.0f,  9.0f }, { 10.0f, 10.0f }, { 24.0f, 12.0f }, { 12.0f, 21.0f }, { 64.0f, 32.0f }, { 21.0f, 11.0f },
    {  9.0f, 11.0f }, { 21.0f, 14.0f }, { 10.0f, 14.0f }, { 13.0f, 13.0f }, {  3.0f, 12.0f }, { 14.0f, 14.0f }, { 11.0f, 14.0f },
};
// ---- end of the icon sheet ----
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "frontend/loadscreen.h"
#include "frontend/fesprite.h"
#include "hud/hudwidget.h"
#include "game/savegame.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "game/eventrequest.h"
#include "frontend/screenmgr.h"
#include "frontend/feheap.h"
#include "frontend/fetext.h"
#include "game/racers.h"
#include "frontend/fecommon.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"           // FindTrackIndex
#include "gamemodes/gamemode.h"
#include "app/racetask.h"
#include "cg1/cgsid.h"
#include "fx/fxtypes.h"
#include "cg1/packedtexture.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"                // g_fileDevice
#include "game/locks.h"
#include "cg1/spheretree.h"               // CPackedTable
#include "app/feloadtask.h"               // FixupTextureTable
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "frontend/randomunlock.h"         // g_feRandom
#include <string.h>
#include <float.h>
#include "render/graphicsmgr.h"
#include "gamemodes/statustable_aae48.h"
#include "app/appstate.h"
#include "frontend/menuflow.h"
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"
#include "core/vec4init.h"
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x00062830
// Menu list 0: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 4 instead of the list.
int NextList0(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 4)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list0[0];
        for (int i = 0; i < req->m_count[1]; i++)
            if (req->m_list0[i] > cur)
                return req->m_list0[i];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x00062880
// Menu list 1: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 20 instead of the list.
int NextList1(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 20)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list1[0];
        for (int i = 0; i < req->m_count[2]; i++)
            if (req->m_list1[i] == cur)
                return req->m_list1[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x000628d0
// Menu list 2: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 10 instead of the list.
int NextList2(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 10)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list2[0];
        for (int i = 0; i < req->m_count[4]; i++)
            if (req->m_list2[i] == cur)
                return req->m_list2[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x00062920
// Menu list 3: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 10 instead of the list.
int NextList3(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 10)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list3[0];
        for (int i = 0; i < req->m_count[4]; i++)
            if (req->m_list3[i] == cur)
                return req->m_list3[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x00062970
// Menu list 6: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 3 instead of the list.
int NextList6(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 3)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list6[0];
        for (int i = 0; i < req->m_count[8]; i++)
            if (req->m_list6[i] == cur)
                return req->m_list6[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x000629c0
// Menu list 4: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 10 instead of the list.
int NextList4(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 10)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list4[0];
        for (int i = 0; i < req->m_count[5]; i++)
            if (req->m_list4[i] == cur)
                return req->m_list4[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x00062a10
// Menu list 5: the entry after `cur` (cur -1 = the first; -1 result = none).
// `plain` set: a plain counter below 5 instead of the list.
int NextList5(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 5)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_list5[0];
        for (int i = 0; i < req->m_count[6]; i++)
            if (req->m_list5[i] == cur)
                return req->m_list5[i + 1];
    }
    return -1;      // one shared `return -1` (see ltcg-matching.md "Shared return tail")
}

// FUNCTION: 0x00062a60
// The car after `cur` whose class is `cls` (or any class when cls is 0 or 0xF); -1 = none.
// `plain` set: scan every car; otherwise the request's car list (+0x1F8, count +0x363).
int __stdcall FindCarOfClass(CFrontEndRequest *req, bool plain, int cls, int cur)
{
    CONV_STACK(cur);
    if (plain) {
        for (int i = cur + 1; i < NUM_CARS; i++) {
            int c = (i == -1 || i >= NUM_CARS) ? 0 : g_carClass[i];
            if (c == cls || cls == 0xF || cls == 0)
                return i;
        }
    } else {
        int n = *(signed char *)((char *)req + 0x363);
        int j = 0;
        if (j < n) {
            const int *p = (const int *)((char *)req + 0x1F8);
            do {
                int v = *p;
                if (v != -1 && v > cur) {
                    int c = (v < NUM_CARS) ? g_carClass[v] : 0;
                    if (c == cls || cls == 0xF || cls == 0)
                        return ((const int *)((char *)req + 0x1F8))[j];
                }
                j++; p++;
            } while (j < n);
        }
    }
    return -1;
}

// FUNCTION: 0x00062b00 ?FormatWithText@@YAXPAGPBGABUCUniText@@@Z
// Expands `fmt` with the text (an empty string when null) into dst.
void FormatWithText(UTF16 *dst, const UTF16 *fmt, const CUniText &text)
{
    CONV_STACK(dst);
    struct { UTF16 empty[0x1E]; const UTF16 *str; } t;
    t.empty[0] = 0;
    t.str = text.text;
    WStrFormat(dst, fmt, t.str ? t.str : t.empty, 0, 0, 0);
}

struct SMenuSelectTail
{
    char pad[0x6B4];
    int  m_6B4;
    int  m_6B8;
    int  m_a[8];                        // +0x6BC
    int  m_b[8];                        // +0x6DC
    int  m_6FC;
    int  m_700;
    int  m_704;
    bool m_708;
    unsigned char m_709;
};

// FUNCTION: 0x00062b40
// Resets the menu selection state at the tail of the request block (this = EAX).
void ResetMenuSelection(CFrontEndRequest *req)
{
    SMenuSelectTail *t = (SMenuSelectTail *)req;
    for (int i = 0; i < 8; i++) {
        t->m_a[i] = 0;
        t->m_b[i] = 0;
    }
    t->m_708 = false;
    t->m_6FC = 0;
    t->m_704 = 0;
    t->m_6B4 = 1;
    t->m_6B8 = 0;
    t->m_709 = 0xFF;
}

extern const char kLoadScreenFile[] = "Data\\LoadScrn.bin";     // 0x0038A26C (p5x: a constant array in the game)

// One entry of the LoadScrn.bin directory at the start of the slots block (16 bytes each).
struct SLoadScrnEntry
{
    int m_00, m_04;
    int m_size;                        // +0x08 bytes to read
    int m_offset;                       // +0x0C file offset (before the 0x800 header)
};

// The status locks that hand out the slot textures' buffers (0x003F9D34..0x003F9DB4; the one at
// 0x003F9DB4 is held while the LoadScrn.bin directory is copied out).

// FUNCTION: 0x00062bd0
// Steps the load of the LoadScrn.bin directory and the slot buffers (this = EDI): grab the table
// buffer, open the file, read its header, copy the directory into the slots block, then grab a
// buffer for each slot texture. Returns true once everything is held.
bool CCarSlots::Func_62BD0()
{
    SLoadScrnEntry *entries = (SLoadScrnEntry *)this;
    if (m_file) {
        switch (m_file->Poll()) {
        case 0:
        case 2:
            return false;
        }
    }
    if (!m_table) {
        m_table = (CPackedTable *)g_statusTable.m_rec074[8].TryAcquire(g_statusTable.mode);
        if (!m_table)
            return false;
    }
    switch (*(int *)((char *)this + 0x6B4)) {
    case 1:
    case 2:
        m_file = g_fileDevice->OpenFile(kLoadScreenFile, 0x11);
        if (m_file)
            *(int *)((char *)this + 0x6B4) = 3;
        return false;
    case 3:
        m_file->Read(m_table, 0x800);
        *(int *)((char *)this + 0x6B4) = 4;
        return false;
    case 4: {
        char *image = (char *)m_table;
        m_numEntries = *image;
        SLoadScrnEntry *directory = (SLoadScrnEntry *)(image + 8);
        for (int entry = 0; entry < m_numEntries; entry++)
            entries[entry] = directory[entry];
        m_file->Close();
        m_file = 0;
        g_statusTable.m_rec074[8].busy = 2;
        *(int *)((char *)this + 0x6B4) = 5;
    }
    // fall through
    case 5:
        for (int slot = 0; slot < 8; slot++) {
            if (!m_tex[slot]) {
                m_tex[slot] = (CPackedTexture *)g_statusTable.m_rec074[slot].TryAcquire(g_statusTable.mode);
                if (!m_tex[slot])
                    break;
            }
        }
        *(int *)((char *)this + 0x6B4) = 0x17;
        return true;
    case 0x17:
        return true;
    }
    return false;
}

// FUNCTION: 0x00062d60
void LoadFeSlotTextures(SCarSlotTextures *slots)
{
    for (int i = 0; i < kNumFeSlotTextures; i++)
        slots->m_fe[i] = g_feTextures->Find(g_feSlotTexNames[i]);
}

// FUNCTION: 0x00062da0
void __stdcall LoadHudSlotTextures(SCarSlotTextures *slots)
{
    for (int i = 0; i < kNumHudSlotTextures; i++)
        slots->m_hud[i] = g_hudTextures->Find(g_hudSlotTexNames[i]);
}

// FUNCTION: 0x00062de0
// Loads the car's texture into slot `index` (a packed copy) unless it already holds it.
bool CCarSlots::Set(int index, SCarId car, int colour)
{
    char texName[16];
    CgsIDToString(*(CgsID *)&car, texName);
    char *end = texName + 11;
    while (*end == ' ' && end >= texName)
        *end-- = 0;
    if (!m_tex[index] || strcmp((const char *)m_tex[index] + 0x48, texName) != 0)
    {
        CPackedTexture *srcTex = (CPackedTexture *)g_feTextures->Find(texName);
        CPackedTexture *dstTex = m_tex[index];
        int size = srcTex->GetDataSize();
        srcTex->Unfixup();
        memcpy(dstTex, srcTex, size);
        srcTex->Fixup();
        dstTex->Fixup();
        m_colour[index] = colour % srcTex->m_numSurfaces;
    }
    return true;
}

// FUNCTION: 0x00062ee0
// Steps the background load of the next LoadScrn.bin image: open, seek to a random
// entry, read it, then fix up the table. Returns true once the image is ready.
bool CCarSlots::Func_62EE0()
{
    SLoadScrnEntry *entries = (SLoadScrnEntry *)this;
    if (m_file) {
        switch (m_file->Poll()) {
        case 0:
        case 2:
            return false;
        }
    }
    switch (*(int *)((char *)this + 0x6B8)) {
    case 0: // open the file
        m_file = g_fileDevice->OpenFile(kLoadScreenFile, 0x11);
        if (m_file)
            *(int *)((char *)this + 0x6B8) = 1;
        return false;
    case 1: // pick the next entry (random start) and seek to it
        if (m_cur == -1)
            m_cur = g_feRandom.Int() % m_numEntries;
        m_cur++;
        if (m_cur == m_numEntries)
            m_cur = 0;
        m_file->Seek((__int64)(entries[m_cur].m_offset + 0x800), 0);
        *(int *)((char *)this + 0x6B8) = 2;
        return false;
    case 2: // read the entry's data
        m_file->Read(m_table, entries[m_cur].m_size);
        *(int *)((char *)this + 0x6B8) = 3;
        return false;
    case 3: { // close, fix up textures, publish the image
        m_file->Close();
        CPackedTable *table = m_table;
        m_file = 0;
        FixupTextureTable(table);
        m_image = table->m_entries[0].m_data;
        *(int *)((char *)this + 0x6B8) = 0;
        return true;
    }
    }
    return false;
}
#include "core/startvalue.h"
#include "core/vec4init.h"
extern const char *const g_feSlotTexNames[kNumFeSlotTextures] = { // 0x0038A280
    "alpine-st1", "alpine-st2", "dockside-st1", "dockside-st2", "downtown-st1", "downtown-st2", "goldencity-st1",
    "goldencity-st2", "islandparadise-st1", "islandparadise-st2", "riviera-st1", "riviera-st2", "silverlake-ST1",
    "silverlake-ST2", "vineyard-st1", "vineyard-st2", "waterfront-st1", "waterfront-st2", "wintercity-st1",
    "wintercity-st2", "shadow", "HDWaterfront", "HDDowntown", "HDSilverLake", "HDWinterCity", "HDAlpine", "HDRiviera",
    "HDVineyard", "HDGoldenCity", "HDDockside", "HDIslandParadise", "SilverCup", "easy", "advanced", "expert",
    "champion", "driving-skills", "PCWinterCity", "PCAlpine", "PCVineyard", "PCDockside", "PCIslandParadise",
    "PCGoldenCity", "PCus-p2p2a", "PCeu-p2p2", "PCSilverLake", "PCSpecialGP1", "RaceIcon", "RacePulse", "RaceHollow",
    "CrashIcon", "CrashPulse", "CrashHollow", "GPIcon", "GPPulse", "StartFlag", "Tick_MedalEmpty", "Tick_MedalB",
    "Tick_MedalS", "Tick_MedalG", "Car_Medalgold", "Car_MedalEmpty", "Padlock", "WinCar_icon", "Traffic_Cam",
    "Takedown", "USA1", "US_LSat", "SatMapU_L1", "SatMapU_L2", "SatMapU_L3", "SatMapU_L4", "SatMapU1_1", "SatMapU2_1",
    "SatMapU3_1", "SatMapU1_2", "SatMapU2_2", "SatMapU3_2", "Europe1", "EU_LSat", "SatMapE_L1", "SatMapE_L2",
    "SatMapE_L3", "SatMapE_L4", "SatMapE1_1", "SatMapE2_1", "SatMapE3_1", "SatMapE1_2", "SatMapE2_2", "SatMapE3_2",
    "ASIA1", "AU_LSat", "SatMapA_L1", "SatMapA_L2", "SatMapA_L3", "SatMapA_L4", "SatMapA1_1", "SatMapA2_1",
    "SatMapA3_1", "SatMapA1_2", "SatMapA2_2", "SatMapA3_2", "World_Map", "USA", "Alaska", "FarEast", "Europe", "Halo",
    "Completion_icons", "FE_element03", "titlescreen_logo", "Circuit_glow", "Circuit_line", "GB", "Dutch", "Spanish",
    "Swedish", "France", "Germany", "Italian", "Japanese", "ProgDots", "ProgMap", "CarArrow", "Blocked",
    "Gotfriendrequest", "Invitation", "Mail", "Sentfriendrequest", "Voiceenabled", "Friendonline", "GotInvitation",
    "Memory_Card", "Toolbox", "TrainingCar", "DD_Icons", "Globe", "Trophy", "Car", "Polariods", "Letter", "Newspaper",
    "points_globe",
};
extern const char *const g_hudSlotTexNames[kNumHudSlotTextures] = { // 0x0038A4C0
    "FE", "BG", "b3logo", "grid", "small_curve", "big_curve", "box_curve", "16_curve", "box_curveb", "16_curveb",
    "circle", "shutter", "buttons", "dpad", "MedalGold", "MedalSilver", "MedalBronze", "Tick", "lobby",
    "hud_sign_exclam", "HUD_Sign_Flame", "HUD_Signs_TD", "HUD_Sign_Crash", "sign_tip", "cross", "cup", "LOADCAR2",
    "LOADCAR1", "FE_Element01", "Arrow",
};
