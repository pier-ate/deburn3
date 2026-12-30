// The front-end's shared textures (g_carSlots): eight slots for car pictures, the loading screen's picture out of
// Data\LoadScrn.bin, and the icons. Also the lists of the results request (g_frontEndRequest) that name what is new.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
// 0x0038A180: width and height of 14 icons in pixels; nothing reads the table (its name is a guess).
extern const float krIconSizes[14][2] = {
    { 32.0f, 32.0f }, { 17.0f,  9.0f }, { 10.0f, 10.0f }, { 24.0f, 12.0f }, { 12.0f, 21.0f }, { 64.0f, 32.0f }, { 21.0f, 11.0f },
    {  9.0f, 11.0f }, { 21.0f, 14.0f }, { 10.0f, 14.0f }, { 13.0f, 13.0f }, {  3.0f, 12.0f }, { 14.0f, 14.0f }, { 11.0f, 14.0f },
};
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

// The front-end icon sheet, filled by the file's last start-up function (0x269CC0).
#include "frontend/feiconuvs.h"
CFeUVRect g_iconRects[21] = {                          // 0x005576B0
    CFeUVRect(0.0f,         0.0f,        1.0f,         1.0f),
    CFeUVRect(0.015625f,    0.59375f,    0.34375f,     0.9375f),
    CFeUVRect(0.390625f,    0.59375f,    0.53125f,     0.9375f),
    CFeUVRect(0.53125f,     0.59375f,    0.390625f,    0.9375f),
    CFeUVRect(0.15625f,     0.03125f,    0.484375f,    0.46875f),
    CFeUVRect(0.578125f,    0.5625f,     0.78125f,     0.96875f),
    CFeUVRect(0.8125f,      0.53125f,    0.96875f,     0.96875f),
    CFeUVRect(0.03125f,     0.0625f,     0.078125f,    0.4375f),
    CFeUVRect(0.515625f,    0.03125f,    0.734375f,    0.46875f),
    CFeUVRect(0.78125f,     0.03125f,    0.953125f,    0.46875f),
    CFeUVRect(0.03125f,     0.03125f,    0.96875f,     0.96875f),
    CFeUVRect(0.017578125f, 0.22265625f, 1.0f,         0.79296875f),
    CFeUVRect(0.04296875f,  0.18359375f, 0.826171875f, 0.95703125f),
    CFeUVRect(0.0625f,      0.6875f,     0.59375f,     0.96875f),
    CFeUVRect(0.0625f,      0.96875f,    0.59375f,     0.6875f),
    CFeUVRect(0.65625f,     0.65625f,    0.96875f,     0.96875f),
    CFeUVRect(0.65625f,     0.96875f,    0.96875f,     0.65625f),
    CFeUVRect(0.0f,         0.0f,        0.375f,       0.375f),
    CFeUVRect(0.0f,         0.375f,      0.375f,       0.0f),
    CFeUVRect(0.3125f,      0.0f,        0.5f,         0.65625f),
    CFeUVRect(0.5f,         0.0f,        0.3125f,      0.65625f),
};
#include "core/inobject.h"
#include "frontend/raceresults.h"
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
#include "frontend/online/lobbypage.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "gamemodes/onlinemodeglobals.h"
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"           // FindTrackIndex
#include "gamemodes/gamemode.h"
#include "app/racetask.h"
#include "cg1/cgsid.h"
#include "fx/fxtypes.h"
#include "cg1/packedtexture.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"                // g_fileDevice
#include "game/memoryblock.h"
#include "cg1/spheretree.h"               // CPackedTable
#include "app/feloadtask.h"               // FixupTextureTable
#include "frontend/online/gameoptions.h"
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "frontend/randomunlock.h"         // g_feRandom
#include <string.h>
#include <float.h>
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"
#include "app/appstate.h"
#include "frontend/menuflow.h"
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"
#include "core/vec4init.h"
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"

// NextNewTargetGroup to NextNewVideo walk through what the race just won, one list for each kind of award: they return the entry after
// `cur` (-1 for the first one), or -1 at the end. `plain` (the debug menu's g_showAllAwards) goes through every award of
// the kind instead of the list.

// FUNCTION: 0x00062830
// The groups of takedown targets that are now complete (a trophy each).
int NextNewTargetGroup(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 4)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_newTargetGroups[0];
        for (int i = 0; i < req->m_count[NEWLIST_TARGET_GROUPS]; i++)
            if (req->m_newTargetGroups[i] > cur)
                return req->m_newTargetGroups[i];
    }
    return -1;      // must stay one shared return
}

// FUNCTION: 0x00062880
// The signature takedowns.
int NextNewSignature(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 20)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_newSignatures[0];
        for (int i = 0; i < req->m_count[NEWLIST_SIGNATURES]; i++)
            if (req->m_newSignatures[i] == cur)
                return req->m_newSignatures[i + 1];
    }
    return -1;      // must stay one shared return
}

// FUNCTION: 0x000628d0
// The special events that are now open. The loop uses the length of the next list, the golds, instead of its own
// (NEWLIST_SPECIAL_EVENTS), probably a mistake of the original: with several new events, those after the first can be left out.
int NextNewSpecialEvent(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 10)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_newSpecialEvents[0];
        for (int i = 0; i < req->m_count[NEWLIST_SPECIAL_GOLDS]; i++)
            if (req->m_newSpecialEvents[i] == cur)
                return req->m_newSpecialEvents[i + 1];
    }
    return -1;      // must stay one shared return
}

// FUNCTION: 0x00062920
// The special events won with gold (a postcard each).
int NextNewSpecialGold(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 10)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_newSpecialGolds[0];
        for (int i = 0; i < req->m_count[NEWLIST_SPECIAL_GOLDS]; i++)
            if (req->m_newSpecialGolds[i] == cur)
                return req->m_newSpecialGolds[i + 1];
    }
    return -1;      // must stay one shared return
}

// FUNCTION: 0x00062970
// The videos: race events, crash events, credits.
int NextNewVideo(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 3)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_newVideos[0];
        for (int i = 0; i < req->m_count[NEWLIST_VIDEOS]; i++)
            if (req->m_newVideos[i] == cur)
                return req->m_newVideos[i + 1];
    }
    return -1;      // must stay one shared return
}

// FUNCTION: 0x000629c0
// The headlines won in crash events.
int NextNewHeadline(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 10)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_newHeadlines[0];
        for (int i = 0; i < req->m_count[NEWLIST_HEADLINES]; i++)
            if (req->m_newHeadlines[i] == cur)
                return req->m_newHeadlines[i + 1];
    }
    return -1;      // must stay one shared return
}

// FUNCTION: 0x00062a10
// The race series of a car class (compact, muscle, coupe, sports, super).
int NextNewSeries(CFrontEndRequest *req, int cur, bool plain)
{
    if (plain) {
        if (cur + 1 < 5)
            return cur + 1;
    } else {
        if (cur == -1)
            return req->m_newSeries[0];
        for (int i = 0; i < req->m_count[NEWLIST_SERIES]; i++)
            if (req->m_newSeries[i] == cur)
                return req->m_newSeries[i + 1];
    }
    return -1;      // must stay one shared return
}

// FUNCTION: 0x00062a60
// The car after `cur` that is earned with `cls` (CARUNLOCK_; CARUNLOCK_ALWAYS or 0xF: with anything); -1 = none.
// `plain` set: scan every car; otherwise the request's car list.
int __stdcall FindCarOfClass(CFrontEndRequest *req, bool plain, int cls, int cur)
{
    CONV_STACK(cur);        // ONLY-MATCHING
    if (plain) {
        for (int i = cur + 1; i < NUM_CARS; i++) {
            int earnedWith = (i == -1 || i >= NUM_CARS) ? CARUNLOCK_ALWAYS : g_carUnlockKind[i];
            if (earnedWith == cls || cls == 0xF || cls == CARUNLOCK_ALWAYS)
                return i;
        }
    } else {
        int count = req->m_count[NEWLIST_CARS];
        int entry = 0;
        if (entry < count) {
            const int *newCar = req->m_newCars;
            do {
                int car = *newCar;
                if (car != -1 && car > cur) {
                    int earnedWith = (car < NUM_CARS) ? g_carUnlockKind[car] : CARUNLOCK_ALWAYS;
                    if (earnedWith == cls || cls == 0xF || cls == CARUNLOCK_ALWAYS)
                        return req->m_newCars[entry];
                }
                entry++; newCar++;
            } while (entry < count);
        }
    }
    return -1;
}

// FUNCTION: 0x00062b00 ?FormatWithText@@YAXPAGPBGABUCUniText@@@Z
// Expands `fmt` with the text (an empty string when null) into dst.
void FormatWithText(UTF16 *dst, const UTF16 *fmt, const CUniText &text)
{
    CONV_STACK(dst);        // ONLY-MATCHING
    struct { UTF16 empty[0x1E]; const UTF16 *str; } t;
    t.empty[0] = 0;
    t.str = text.text;
    WStrFormat(dst, fmt, t.str ? t.str : t.empty, 0, 0, 0);
}

// FUNCTION: 0x00062b40
// Resets the state of the slots.
void ResetCarSlots(CCarSlots *slots)
{
    for (int i = 0; i < 8; i++) {
        slots->m_tex[i] = 0;
        slots->m_colour[i] = 0;
    }
    slots->m_numEntries = 0;
    slots->m_table = 0;
    slots->m_file = 0;
    slots->m_loadStep = LOADSTEP_BEGIN;
    slots->m_pictureStep = CCarSlots::PICTURE_OPEN_FILE;
    slots->m_cur = -1;
}

extern const char kLoadScreenFile[] = "Data\\LoadScrn.bin";     // 0x0038A26C (must be an array)

// The status locks that hand out the slot textures' buffers (0x003F9D34..0x003F9DB4; the one at
// 0x003F9DB4 is held while the LoadScrn.bin directory is copied out).

// FUNCTION: 0x00062bd0
// Steps the load of the LoadScrn.bin directory and the slot buffers: grab the table
// buffer, open the file, read its header, copy the directory into the slots block, then grab a
// buffer for each slot texture. Returns true once that is done; when a buffer could not be had, that slot and those after it
// stay 0 and are not tried again.
bool CCarSlots::LoadDirectory()
{
    if (m_file) {
        switch (m_file->Poll()) {
        case FILESTATE_CLOSED:
        case FILESTATE_BUSY:
            return false;
        }
    }
    if (!m_table) {
        m_table = (CPackedTable *)g_memoryManager.m_loadingScreen[8].TryAcquire(g_memoryManager.mode);
        if (!m_table)
            return false;
    }
    switch (m_loadStep) {
    case LOADSTEP_BEGIN:
    case LOAD_OPEN_FILE:
        m_file = g_fileDevice->OpenFile(kLoadScreenFile, FILEOPEN_READ | FILEOPEN_ASYNC);
        if (m_file)
            m_loadStep = LOAD_READ_DIRECTORY;
        return false;
    case LOAD_READ_DIRECTORY:
        m_file->Read(m_table, 0x800);
        m_loadStep = LOAD_TAKE_DIRECTORY;
        return false;
    case LOAD_TAKE_DIRECTORY: {
        char *image = (char *)m_table;
        m_numEntries = *image;
        SLoadScrnEntry *directory = (SLoadScrnEntry *)(image + 8);
        for (int entry = 0; entry < m_numEntries; entry++)
            m_directory[entry] = directory[entry];
        m_file->Close();
        m_file = 0;
        g_memoryManager.m_loadingScreen[8].busy = 2;
        m_loadStep = LOAD_TAKE_BUFFERS;
    }
    // fall through
    case LOAD_TAKE_BUFFERS:
        for (int slot = 0; slot < 8; slot++) {
            if (!m_tex[slot]) {
                m_tex[slot] = (CPackedTexture *)g_memoryManager.m_loadingScreen[slot].TryAcquire(g_memoryManager.mode);
                if (!m_tex[slot])
                    break;
            }
        }
        m_loadStep = LOADSTEP_READY;
        return true;
    case LOADSTEP_READY:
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
// Loads the car's texture into slot `index` (a packed copy) unless it already holds it; then the old colour stays as well. The
// rows of the results show both as an icon (AddTextureIcon in widgets/postevent.cpp).
bool CCarSlots::Set(int index, SCarId car, int colour)
{
    char texName[16];
    CgsIDToString(*(CgsID *)&car, texName);
    char *end = texName + 11;
    while (*end == ' ' && end >= texName)
        *end-- = 0;
    if (!m_tex[index] || strcmp(m_tex[index]->m_name, texName) != 0)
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
// Steps the background load of the next LoadScrn.bin image: open, seek to the entry after the last one shown (the first
// time to a random one), read it, then fix up the table. Returns true once the image is ready.
bool CCarSlots::UpdateLoadPicture()
{
    if (m_file) {
        switch (m_file->Poll()) {
        case FILESTATE_CLOSED:
        case FILESTATE_BUSY:
            return false;
        }
    }
    switch (m_pictureStep) {
    case PICTURE_OPEN_FILE:
        m_file = g_fileDevice->OpenFile(kLoadScreenFile, FILEOPEN_READ | FILEOPEN_ASYNC);
        if (m_file)
            m_pictureStep = PICTURE_SEEK;
        return false;
    case PICTURE_SEEK: // pick the next entry (random start) and seek to it
        if (m_cur == -1)
            m_cur = g_feRandom.Int() % m_numEntries;
        m_cur++;
        if (m_cur == m_numEntries)
            m_cur = 0;
        m_file->Seek((__int64)(m_directory[m_cur].m_offset + 0x800), 0);
        m_pictureStep = PICTURE_READ;
        return false;
    case PICTURE_READ: // read the entry's data
        m_file->Read(m_table, m_directory[m_cur].m_size);
        m_pictureStep = PICTURE_FINISH;
        return false;
    case PICTURE_FINISH: { // close, fix up textures, publish the image
        m_file->Close();
        CPackedTable *table = m_table;
        m_file = 0;
        FixupTextureTable(table);
        m_image = table->m_entries[0].m_data;
        m_pictureStep = PICTURE_OPEN_FILE;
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
CCarSlots g_carSlots;                                    // 0x00464018
