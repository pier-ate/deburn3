// Front-end load screen / menu-selection TU (config/tu_split.csv tu 119, 0x60570-0x63B80).
// Placeholder names.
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

// Link-only (RULES p572): the game reloads g_session after stores through pointers and never takes its address; the
// harness escapes it, but in the final link it is a plain extern whose loads LTCG hoists. /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeSession[] = { &g_session, &g_textBank, &g_73B8A8 };


// FUNCTION: 0x00061e00
// Applies a pending profile change (this = the request block in EBX).
void __stdcall ApplyPendingProfile(CFrontEndRequest *req, int delta, int a, int b)
{
    CONV_STACK(a);
    if (req->m_dirty) {
        req->m_dirty = false;
        SProfileRecord *profile = g_profile;
        ProfileAdd(delta, profile, a, b);
        ApplyProfile(profile);
        RefreshMenuLists(req);
    }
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

// The menu lists: what g_calculatedData has open and g_profileCopyB, its copy from before the race, has not.
#define g_tourRaceArgs IN_OBJECT(g_eventRequest, 0xc0, int (*)[])  // 0x00463BB0 (src/track/C_vt_003AA0F8.cpp)
int __fastcall NextOpenCup(int cup, int unusedEdx, int unusedStack);    // 0x1BDB0 (profile_001.cpp)
bool __stdcall Func_1E3D0(bool flag, SProfileRecord *record, int region);   // 0x1E3D0 (profile_001.cpp)
bool __stdcall Func_1E4C0(bool flag, SProfileRecord *record, int region);   // 0x1E4C0 (profile_001.cpp)

// The first index after `cur` set in the first table but not in the second (-1 = none).
static __forceinline int NextUnset(const bool *a, const bool *b, int n, int cur)
{
    int i = cur + 1;
    for (; i < n; i++) {
        if (a[i] && !b[i])
            return i;
    }
    return -1;
}

static __forceinline bool IsPlain(const SProfileRecord *p)
{
    if (p->m_49A)
        return false;
    return true;
}

// FUNCTION: 0x00062470
// Rebuilds the menu lists of the request block (one pass per list), then picks the region the
// menu starts on.
void __stdcall RefreshMenuLists(CFrontEndRequest *request)
{
    SProfileRecord *profile = g_profile;
    for (int listIdx = 0; listIdx < 12; listIdx++) {
        int entry = -1;
        request->m_count[listIdx] = 0;
        do {
            switch (listIdx) {
            case 0:
                entry = NextUnset(g_calculatedData.m_targetMet, g_profileCopyB.m_targetMet, 20, entry);
                request->m_listA[request->m_count[0]++] = entry;
                break;
            case 1:
                entry = NextOpenCup(entry, 0, (int)profile);
                request->m_list0[request->m_count[1]++] = entry;
                break;
            case 2:
                entry = NextUnset(g_calculatedData.m_signatureDone, g_profileCopyB.m_signatureDone, 20, entry);
                request->m_list1[request->m_count[2]++] = entry;
                break;
            case 3:
                entry = NextUnset(g_calculatedData.m_specialUnlocked, g_profileCopyB.m_specialUnlocked, 10, entry);
                request->m_list2[request->m_count[3]++] = entry;
                break;
            case 4:
                entry = NextUnset(g_calculatedData.m_specialGold, g_profileCopyB.m_specialGold, 10, entry);
                request->m_list3[request->m_count[4]++] = entry;
                break;
            case 7:
                entry = NextUnset(g_calculatedData.m_carUnlocked, g_profileCopyB.m_carUnlocked, 0x43, entry);
                request->m_list7[request->m_count[7]++] = entry;
                break;
            case 6:
                entry = NextUnset(g_calculatedData.m_seriesOpen, g_profileCopyB.m_seriesOpen, 5, entry);
                request->m_list5[request->m_count[6]++] = entry;
                break;
            case 5:
                entry = NextUnset(g_calculatedData.m_headlineDone, g_profileCopyB.m_headlineDone, 10, entry);
                request->m_list4[request->m_count[5]++] = entry;
                break;
            case 8:
                entry = NextUnset(g_calculatedData.m_videoOpen, g_profileCopyB.m_videoOpen, 3, entry);
                request->m_list6[request->m_count[8]++] = entry;
                break;
            case 9:
            case 10:
            case 11:
                entry = -1;
                break;
            }
        } while (entry != -1);
    }
    request->m_398 = -1;
    int currentRegion = g_tourRaceArgs[8];
    for (int region = 0; region < 3; region++) {
        if (region != currentRegion && Func_1E3D0(IsPlain(profile), profile, region)) {
            if (currentRegion != 0 && Func_1E4C0(IsPlain(profile), profile, 0)) {
                request->m_398 = 0;
                return;
            }
            if (currentRegion != 1 && Func_1E4C0(IsPlain(profile), profile, 1)) {
                request->m_398 = 1;
                return;
            }
            if (currentRegion != 2 && Func_1E4C0(IsPlain(profile), profile, 2))
                request->m_398 = 2;
            return;
        }
    }
}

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

// FUNCTION: 0x00063670 ?Reset@CFeFade@@
// Resets the front-end object at 0x557880 (this=EAX): releases the current screen and every
// active widget, then clears the transient string pool at +0x1F8 (CFeStringPool, m_next at +0x1800).
void CFeFade::Reset()
{
    char *self = (char *)this;
    CFeWidget *screen = *(CFeWidget **)(self + 0x1F0);
    *(int *)(self + 0x1E4) = 6;
    screen->Release();
    CFeWidget *w = *(CFeWidget **)(self + 0x1D8);
    *(CFeWidget **)(self + 0x1F0) = 0;
    for (; w; w = w->m_next) {
        if (w->m_active)
            w->Release();
    }
    CFeStringPool *pool = (CFeStringPool *)(self + 0x1F8);
    pool->m_next = pool->m_buf;
    memset(pool->m_buf, 0, sizeof(pool->m_buf));
}

// FUNCTION: 0x00061570
// The racer-info block (racer+0x1984) of the racer with the smallest timer (racer+0x16DC) among
// those with a non-null +0x16D8 and the flag at +0x1772; racer 0's when none qualifies.
void *FindLoadScreenRacerInfo()
{
    char *found = (char *)g_raceState.racers[0];
    float best = 3.4028235e+38f;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        char *r = (char *)g_raceState.racers[i];
        if (*(int *)(r + 0x16D8) != 0 && *(bool *)(r + 0x1772) && best > *(float *)(r + 0x16DC)) {
            best = *(float *)(r + 0x16DC);
            found = r;
        }
    }
    return found + 0x1984;
}

// The body of FormatWithText (0x62B00) for a plain text pointer: expands `fmt` with `text` (an empty string when null).
static __forceinline void FormatCaption(const UTF16 *text, const UTF16 *fmt, UTF16 *dst)
{
    struct { UTF16 empty[0x1E]; const UTF16 *str; } t;
    t.empty[0] = 0;
    t.str = text;
    WStrFormat(dst, fmt, t.str ? t.str : t.empty, 0, 0, 0);
}

// FUNCTION: 0x000615d0 (h5p 60 -> MATCH: each arm calls the same inline, FormatCaption, which owns the text struct. History: esc170 135 -> 104: one WStrFormat call per flagB arm, each with its own fmt local (the game pushes the flagB arm's args itself and jumps into the shared `lea edi; xor ebx,ebx; push edi; call` tail; one shared fmt local 136, dst local 150); WStrFormat's arg4 is already EBX here, and the WStrFormat1 wrapper changes nothing (104). Left: ours keeps fmt in EBX (game EBP, saved at entry; ours saves EBP only around the racer loop), so the game's 3 pushes vs our 2 shift every [esp] slot by 4; the flagA switch's block layout (game: `done` in CL, case 5 tail-duplicated into the 0x357/0x35A arm) differs; tried: `char *r` outside the loop, fmt declared at the top (both 104). Earlier: orig keeps ebp (pushed at entry) for the format string and edx for the lobby state; tried: fmt local per arm / hoisted / direct m_heading; esc381 91 -> 60: per-arm calls again on top of the later fixes (the shared call had drifted back in): a fmt local in both arms 60, block->m_heading read inline in the flagB arm 62, in both arms 69; the arms' args, the tail and the flag/switch layout now agree. Left: fmt in EBX where the game has EBP (saved at entry with EBX, so every [esp] is 4 off); no change from fmt declared at block or function scope (60), allDone as int 80; esc383: flagB arms swapped (`if (!flagB)` first) 99)
// f9d (read only): our build also uses EBP for the racer loop's `[r+0x16D8]` load but saves it around the loop
// (`push ebp` after the `jle`, `pop ebp` at the loop exit), because nothing else lives in EBP; the game saves EBP at
// entry because fmt lives there too. So the one open point is fmt's home (EBX free in both at that point).
// Sets up the result screen layout for the lobby outcome (block = ESI): the three texts and the mode
// by the lobby state (g_73B8A8) and whether every racer has finished; the 0x359 caption is a format
// string filled with a racer's info block.
void Func_615D0(CFrontEndRequest *block)
{
    block->m_recordRows = 0xE;
    block->m_statRows = 9;
    bool flagA = false;
    bool flagB = false;
    int first, second, third;
    if (g_73B8A8 == 2) {
        second = 0x257;
        block->m_medal = 3;
        third = 0xF90;
        block->m_headingStyle = 4;
        first = second;
    } else if (g_73B8A8 == 3) {
        second = 0x345;
        block->m_medal = 3;
        third = 0x318;
        block->m_headingStyle = 4;
        first = second;
    } else {
        bool allDone = true;
        {
            int i = 0;
            while (i < g_raceState.numRacers) {
                char *r = (char *) g_raceState.racers[i];
                if (*(char *)(r + 0x1170) == 0) {
                    if (*(int *)(r + 0x16D8) == 0) {
                        allDone = false;
                    }
                }
                i++;
            }
        }
        if ((g_73B8A8 == 1) && (*(bool *)((char *) & g_raceState.racerPool[0] + 0x1770))) {
            block->m_headingStyle = 4;
            first = 0x36F;
            second = 0x359;
            third = 0xF90;
            flagB = true;
        } else if (!(g_73B8A8 == 4 && !(*(bool *)((char *) & g_raceState.racerPool[0] + 0x1770)) && !allDone)) {
            switch (g_73B8A8) {
            case 1 :
                flagA = false;
                break;
            case 4 :
                flagA = !(*(bool *)((char *) & g_raceState.racerPool[0] + 0x1770));
                break;
            case 5 :
                flagA = (*(bool *)((char *) & g_raceState.racerPool[0] + 0x1770));
                break;
            }
            if ((*(bool *)((char *) & g_raceState.racerPool[0] + 0x1770)) != flagA) {
                first = 0x358;
                block->m_headingStyle = 4;
            } else {
                first = 0x357;
                block->m_headingStyle = 1;
            }
            if (flagA) {
                second = 0x35A;
                third = 0x35C;
            } else {
                second = 0x359;
                third = 0x35B;
            }
        } else {
            block->m_headingStyle = 4;
            first = 0x36F;
            second = 0x263;
            third = 0xF90;
            flagB = true;
        }
    }
    if (first < 0xF90) {
        block->m_title = g_textBank->strings[first];
    }
    if (second < 0xF90) {
        block->m_heading = g_textBank->strings[second];
    }
    if (0xF90 > third) {
        block->m_caption = g_textBank->strings[third];
    }
    if (second == 0x359) {
        if (flagB)
            FormatCaption((const UTF16 *)((char *) & g_raceState.racerPool[0] + 0x1984), block->m_heading, block->m_headingText);
        else
            FormatCaption((const UTF16 *) FindLoadScreenRacerInfo(), block->m_heading, block->m_headingText);
        block->m_heading = block->m_headingText;
    }
}

// FUNCTION: 0x000617d0
// Fills a load-screen block with the race result layout (block = ESI): the first text by the lobby
// state (g_73B8A8); then, for a ranked result (m_inSeries), heading/caption/mode by the player's rank,
// otherwise by whether the race value beats the track record.
void Func_617D0(CFrontEndRequest *block)
{
    block->m_recordRows = 2;
    block->m_statRows = 9;
    block->m_statsTextId = 0x9B3;
    block->m_pointRows[1] = false;
    block->m_pointRows[2] = false;
    block->m_pointRows[3] = false;
    int firstTextId;
    switch (g_73B8A8) {
    case 4:
    case 5:
        firstTextId = 0x330;
        break;
    case 1:
        firstTextId = 0x323;
        break;
    default:
        firstTextId = 0x331;
        break;
    }
    int headingId;
    int captionId;
    if (block->m_inSeries) {
        switch (*(int *)((char *)&g_raceState.racerPool[0] + 0x1744)) {
        case 0:
            headingId = 0x334;
            captionId = 0x317;
            block->m_headingStyle = 3;
            block->m_medal = 2;
            break;
        case 1:
            headingId = 0x333;
            captionId = 0x316;
            block->m_headingStyle = 2;
            block->m_medal = 1;
            break;
        case 2:
            headingId = 0x332;
            captionId = 0x315;
            block->m_headingStyle = 1;
            block->m_medal = 0;
            break;
        default:
            headingId = 0x335;
            captionId = 0x318;
            block->m_headingStyle = 4;
            break;
        }
    } else {
        int bestRecord = 0x7FFFFFFF;
        CgsID track = *(CgsID *)&g_raceState.f0c;
        char *record = (char *)&g_progress + FindTrackIndex(track) * 0x230;
        if (record)
            bestRecord = *(int *)(record + 0x114);
        if (*(int *)((char *)&g_raceState.racerPool[0] + 0x1738) > bestRecord) {
            headingId = 0x337;
            captionId = 0x339;
            block->m_headingStyle = 1;
        } else {
            headingId = 0x338;
            captionId = 0x33A;
            block->m_headingStyle = 4;
        }
    }
    if (firstTextId < 0xF90)
        block->m_title = g_textBank->strings[firstTextId];
    if (headingId < 0xF90)
        block->m_heading = g_textBank->strings[headingId];
    if (captionId < 0xF90)
        block->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x000610d0
// Sets up the result screen layout for the race outcome: in a ranked/online result (m_inSeries) the heading
// and caption texts and the mode follow the player's rank; otherwise they depend on whether the race
// time beats the track's best.
void Func_610D0(CFrontEndRequest *screen)
{
    screen->m_recordRows = 0xD;
    screen->m_statRows = 1;
    screen->m_pointRows[0] = false;
    screen->m_pointRows[1] = false;
    int headingId;
    int captionId;
    if (screen->m_inSeries) {
        screen->m_statsTextId = 0x9B2;
        switch (*(int *)((char *)&g_raceState.racerPool[0] + 0x1740)) {
        default:
            headingId = 0x343;
            captionId = 0x318;
            screen->m_headingStyle = 4;
            break;
        case 2:
            headingId = 0x340;
            captionId = 0x315;
            screen->m_headingStyle = 1;
            screen->m_medal = 0;
            break;
        case 1:
            headingId = 0x341;
            captionId = 0x316;
            screen->m_headingStyle = 2;
            screen->m_medal = 1;
            break;
        case 0:
            headingId = 0x342;
            captionId = 0x317;
            screen->m_headingStyle = 3;
            screen->m_medal = 2;
            break;
        }
    } else {
        float bestTime = FLT_MAX;
        screen->m_statsTextId = 0x9B1;
        CgsID track = *(CgsID *)&g_raceState.f0c;
        char *trackRecord = (char *)&g_progress + FindTrackIndex(track) * 0x230;
        if (trackRecord)
            bestTime = *(float *)(trackRecord + 0x88);
        if (bestTime > *(float *)((char *)&g_raceState.racerPool[0] + 0x170C)) {
            headingId = 0x346;
            captionId = 0x348;
            screen->m_headingStyle = 1;
        } else {
            headingId = 0x347;
            captionId = 0x349;
            screen->m_headingStyle = 4;
        }
    }
    screen->m_heading = g_textBank->strings[headingId];
    if (captionId < 0xF90)
        screen->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x00061420
// Sets up the result screen layout for the lobby/online outcome: picks the title, heading and
// caption text ids and the mode by the lobby state (g_73B8A8 2/3) or by the finishing place in g_block73B8A0.
void Func_61420(CFrontEndRequest *block)
{
    block->m_recordRows = 0xD;
    block->m_statRows = 9;
    block->m_statsTextId = 0x9B0;
    int titleId;
    int headingId;
    int captionId;
    if (g_73B8A8 == 2) {
        headingId = 0x257;
        block->m_medal = 3;
        captionId = 0x318;
        block->m_headingStyle = 4;
        titleId = headingId;
    } else if (g_73B8A8 == 3) {
        headingId = 0x345;
        block->m_medal = 3;
        captionId = 0x318;
        block->m_headingStyle = 4;
        titleId = headingId;
    } else {
        short place = *(short *)&g_block73B8A0;
        switch (place) {
        case 1:
            headingId = 0x321;
            captionId = 0x315;
            block->m_headingStyle = 1;
            block->m_medal = 0;
            break;
        case 2:
            headingId = 0x322;
            captionId = 0x316;
            block->m_headingStyle = 2;
            block->m_medal = 1;
            break;
        case 3:
            headingId = 0x323;
            captionId = 0x317;
            block->m_headingStyle = 3;
            block->m_medal = 2;
            break;
        default:
            headingId = 0x324;
            captionId = 0x318;
            block->m_headingStyle = 4;
            break;
        }
        if (!block->m_inSeries) {
            block->m_medal = 3;
            captionId = *(short *)&g_block73B8A0 + 0x318;
        }
        titleId = *(short *)&g_block73B8A0 + 0x30C;
        if (titleId >= 0xF90)
            goto skipTitle;
    }
    block->m_title = g_textBank->strings[titleId];
skipTitle:
    if (headingId < 0xF90)
        block->m_heading = g_textBank->strings[headingId];
    if (captionId < 0xF90)
        block->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x00060ee0
// Fixed layout values, and (when flagged) the mode pair chosen by the mode at g_raceState+0x1794.
void Func_60EE0(CFrontEndRequest *block)
{
    block->m_D4 = true;
    block->m_recordRows = 0x10;
    block->m_statRows = 0x200;
    block->m_statsTextId = 0x9B4;
    if (block->m_inSeries) {
        switch (*(int *)((char *)&g_raceState + 0x1794)) {
        case 0:
            block->m_headingStyle = 3;
            block->m_medal = 2;
            break;
        case 1:
            block->m_headingStyle = 2;
            block->m_medal = 1;
            break;
        case 2:
            block->m_headingStyle = 1;
            block->m_medal = 0;
            break;
        default:
            block->m_headingStyle = 4;
            break;
        }
    }
}

#include "app/appstate.h"
#include "frontend/menuflow.h"
extern int g_screenWidth;               // 0x004D652C (render/eatrax.h clashes with hud/hudwidget.h here)
extern int g_screenHeight;              // 0x004D6530
extern int g_safeAreaLeft;              // 0x004D6B20 (esc62: was swapped)
extern int g_safeAreaRight;             // 0x004D6B24
extern int g_safeAreaTop;               // 0x004D6B28
#define g_fe_4D4244 IN_OBJECT(g_game, 0x2d0a4, int *)  // 0x004D4244 (include/frontend/femisc.h)
#define g_fe_4D537C IN_OBJECT(g_game, 0x2e1dc, int *)  // 0x004D537C (g_game+0x2E1DC)
#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C
#define g_input IN_OBJECT(g_game, 0x706c, CInput *)  // 0x004AE20C
extern float g_fe_557870;               // 0x00557870
extern float g_fe_5592C8;               // 0x005592C8
extern float g_fe_557854;               // 0x00557854 (fade-out ramp scale; placeholder name)
extern float g_fe_557868;               // 0x00557868 (fade-in ramp scale; placeholder name)
struct CFeScreenView { virtual void Tick(); };                          // the current screen (g_feObject+0x1F0), slot 0

// esc568: Func_636D0's CVec2 `scale` realigns its frame in our whole-program link (`and esp,-8`, the game has a
// plain EBP frame), and an aligned caller takes the register params away from everything below it (esc57/esc65):
// CStateMachine::SetState lost EDI and FindState EBX in ltcgfull, costing SetState's 28 callers. A call written in
// a forceinline helper carries no aligned context (esc500), so the SetState call goes through this one.
static __forceinline void FeFadeEnterMenu(CgsID menu)
{
    ((CStateMachine *)&g_menuFlow)->SetState(menu, 0);
}

// The same for the prompt widget's tick (C_vt_003AB4B8::Slot0 0xC2DF0 -> FreeEntry 0xC3260 lost EBX).
static __forceinline void FeTickPrompt(int dt)
{
    g_widgetMgr.m_w5E20.Slot0(dt);
}

// Whether an online player record (its address) has something at +0x11C (-1 = nothing).
static __forceinline int OnlinePlayerHasSlot(int player)
{
    if (*(int *)(player + 0x11C) != -1)
        return 1;
    return 0;
}

// FUNCTION: 0x000636d0 ?Func_636D0@CFeObject@@QAEXXZ (h5p 44 -> MATCH: width and height as floats before dt, both scale
// products in the CVec2 constructor (44 -> 20); the online test as an int inline with two returns (20 -> 2); the hold
// time read in the compare and again into its local in the else arm (2 -> 0). History: esc556: 304 -> 44: CVec2 scale copy (EBP frame
// back, CONV_ALIGN_NEED dropped), the fade arms read and write `timer` through the reference (`timer = dt + timer;
// if (timer >= k) ..; alpha = timer * g`: the game's `addss xmm0,[timer]` / `mulss xmm0,[g]`; a `float t` local
// made g the destination), hold time read once per case 2, `done = false` inside the paused test, the fade-out
// tests as `timer <= 0` (alpha = 0 first), the !g_fe_5A3759 arm first. Left: the game loads dt at the top into
// XMM0 (scale in XMM1) and gives dt its own slot (frame 0x10); dt read at the top in any position before the scale
// store gives the frame but puts dt in XMM1 (118-128), so dt is read after the scale store (frame 8, 44); also
// `mov eax,ecx; mov [0x4D5380],eax` (int/bool locals: no change). Older note: structure and prologue (EBP frame, CVec2 scale) agree; differs in the fade switch codegen: game keeps dt in XMM0 and the 0.4/hold-time constants in XMM1/XMM2 with `addss xmm0,[timer]`, ours loads timer first; `xor cl,cl` (done flag) hoisted to entry in ours vs after the g_app test in the game; case 2 compare shape; tried: raw CFeFade::Reset call, CVec2 scale local)
// f9d: dt read at the top (any position; scale through the CVec2 constructor arguments or one expression; a `step`
// copy for the fade arms; the bits read once into an int for the two tick calls) always gives the game's frame
// (0x10) with dt in XMM1 and the scale temps in XMM0, the reverse of the game (118). The game pushes dt for the tick
// calls as `mov ebx,[ebp-4]` / `mov eax,[ebp-4]; push`, but a float-typed virtual view for Slot0 is worse (130/135).
// A named bool for the 0x4D5380 store: 55.
// Per-frame front-end update (this=ESI=g_feFade): scales the root node to the safe area, advances the
// fade state machine (+0x1E4: 0 fade-in, 1 fade-out, 2 hold, 3/4 fade to the caller's result, 5/6 idle), then
// ticks the screen and the registered widgets.
void CFeObject::Func_636D0()
{
    char *c = (char *)this;
    float w = (float)(g_screenWidth - g_safeAreaLeft - g_safeAreaRight);
    float h = (float)(g_screenHeight - g_safeAreaTop * 2);
    float dt = g_timeStep;
    CVec2 scale(w * g_fe_557870 * 2.44140625e-6f, h * g_fe_5592C8 * 4.3402778e-6f);
    *(CVec2 *)(*(char **)(c + 0x1B4) + 8) = scale;
    float &timer = *(float *)(c + 0x1DC);
    float &alpha = *(float *)(c + 0x1E0);
    int &state = *(int *)(c + 0x1E4);
    bool done;
    if (g_app.paused) {
        done = false;
        switch (state) {
        case 0:
            if (timer >= 0.4f) {
                state = 2;
                timer = 0.0f;
                alpha = 0.0f;
            } else {
                timer = dt + timer;
                if (timer >= 0.4f)
                    alpha = 1.0f;
                else
                    alpha = timer * g_fe_557854;
            }
            break;
        case 2: {
            if (timer >= g_fe_557838) {
                state = 5;
            } else {
                float hold = g_fe_557838;
                timer = dt + timer;
                if (timer >= hold)
                    alpha = 1.0f;
                else
                    alpha = timer * g_fe_557868;
            }
            break;
        }
        case 3:
        case 4:
            if (timer <= 0.0f) {
                if (c[0x19FF]) {
                    timer = 0.4f;
                    alpha = 1.0f;
                    state = 1;
                    c[0x19FF] = 0;
                } else {
                    timer = 0.0f;
                    done = true;
                }
            } else {
                timer = timer - dt;
                if (timer <= 0.0f)
                    alpha = 0.0f;
                else
                    alpha = timer * g_fe_557868;
            }
            break;
        case 1:
            if (timer <= 0.0f) {
                timer = 0.0f;
                done = true;
            } else {
                timer = timer - dt;
                if (timer <= 0.0f)
                    alpha = 0.0f;
                else
                    alpha = timer * g_fe_557854;
            }
            break;
        }
        if (!c[0x19FD]) {
            int mode = g_fe_4D4244;
            if ((mode == 0x17 || mode == 0x18 || mode == 1) && done) {
                ((CFeFade *)this)->Reset();
                int a = *(int *)(c + 0x1E8);
                int b = a < 3 ? *(int *)(c + 0x1EC) : 0;
                if (g_menuFlow.m_current)
                    g_menuFlow.m_current->OnMessage(5, g_menuFlow.m_context, a, b);
            }
        }
        CFeScreenView *screen = *(CFeScreenView **)(c + 0x1F0);
        if (screen) {
            screen->Tick();
            for (CFeWidget *w = *(CFeWidget **)(c + 0x1D8); w; w = w->m_next) {
                if (w->m_active)
                    w->Slot0(*(int *)&dt);
            }
        } else if (g_widgetMgr.m_w5E20.m_active) {
            FeTickPrompt(*(int *)&dt);
        }
        if (!g_input.ActivePadsConnected() && *(void **)(c + 0x1F0) != (void *)g_fe_559F8C && g_game.state != 4) {
            if (!g_fe_5A3759) {
                if (!g_widgetMgr.m_w5E20.m_active) {
                    g_widgetMgr.m_w5E20.m_active = true;
                    g_widgetMgr.m_w5E20.m_0B = false;
                }
                if (g_fe_4D537C == -1 && *(void **)(c + 0x1F0) == 0) {
                    int id = *(int *)((char *)&g_onlinePlayers[g_onlineActivePlayer] + 4);
                    // esc391 BEHAVIOUR FIX: the game stores to 0x4D5380 (g_game.fe2E1E0, mov [0x4D5380],eax at
                    // 0x63A18), not feLocalPlayer (0x4D537C, which it only tests above); was g_game.feLocalPlayer
                    g_game.fe2E1E0 = OnlinePlayerHasSlot(id);
                }
            } else {
                if (!g_widgetMgr.m_w5E20.m_active) {
                    g_widgetMgr.m_w5E20.m_active = true;
                    g_widgetMgr.m_w5E20.m_0B = false;
                }
            }
        }
    }
    if (c[0x19FD]) {
        if (*(void **)(c + 0x1F0) == 0) {
            CgsID menu = 0x94413FA737AAA797ui64;
            FeFadeEnterMenu(menu);
        }
        c[0x19FD] = 0;
    }
}

// FUNCTION: 0x00063a80
// Starts the forward fade (phase 3) with `result`; plays the start cue once (this = g_feFade).
void FeStartScreenForward(CFeFade *fade, int result, bool flag)
{
    char *self = (char *)fade;
    float restart = g_fe_557838;
    *(int *)(self + 0x1E8) = result;
    self[0x19FF] = flag;
    *(float *)(self + 0x1DC) = restart;
    *(int *)(self + 0x1E4) = 3;
    if (result < 3)
        *(int *)(self + 0x1EC) = g_game.input.m_b38;
    if (!g_sfx.m_started) {
        g_sfx.m_started = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00063b00
// Starts the back fade (phase 4) with `result`; plays the back cue once (this = g_feFade).
void FeStartScreenBack(CFeFade *fade, int result, bool flag)
{
    char *self = (char *)fade;
    float restart = g_fe_557838;
    *(int *)(self + 0x1E8) = result;
    self[0x19FF] = flag;
    *(float *)(self + 0x1DC) = restart;
    *(int *)(self + 0x1E4) = 4;
    if (result < 3)
        *(int *)(self + 0x1EC) = g_game.input.m_b38;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00061a20
// Result layout for the mode that compares the first two scores (the lower side wins).
void Func_61A20(CFrontEndRequest *block)
{
    block->m_recordRows = 13;
    block->m_statRows = 14;
    block->m_statsTextId = 0x9B0;
    // volatile: keeps the original's 16-bit loads (plain reads widen to dword loads)
    MATCH_VOLATILE short *pa = (MATCH_VOLATILE short *)((char *)&g_raceState.racerPool[0] + 0x16D0);
    MATCH_VOLATILE short *pb = (MATCH_VOLATILE short *)((char *)&g_raceState.racerPool[1] + 0x16D0);
    short a = *pa, b = *pb;
    if (a < b) {
        block->m_wins[0] = 1;
        block->m_titleStyle = 11;
    } else if (a > b) {
        block->m_wins[1] = 1;
        block->m_titleStyle = 12;
    } else {
        block->m_wins[0] = 1;
        block->m_wins[1] = 1;
        block->m_titleStyle = 10;
    }
    *(int *)((char *)&g_game + 0x2D7C0) += block->m_wins[0];
    *(int *)((char *)&g_game + 0x2D7C4) += block->m_wins[1];
}

// FUNCTION: 0x00061aa0
// Result layout for the mode where a side wins by reaching 5.
void Func_61AA0(CFrontEndRequest *block)
{
    block->m_recordRows = 12;
    block->m_statRows = 8;
    block->m_statsTextId = 0x9B3;
    if (*(int *)((char *)&g_raceState.racerPool[0] + 0x16D8) == 5)
        block->m_wins[0] = 1;
    if (*(int *)((char *)&g_raceState.racerPool[1] + 0x16D8) == 5)
        block->m_wins[1] = 1;
    if (block->m_wins[0] == block->m_wins[1])
        block->m_titleStyle = 10;
    else
        block->m_titleStyle = (block->m_wins[1] < block->m_wins[0]) ? 11 : 12;
    *(int *)((char *)&g_game + 0x2D7C0) += block->m_wins[0];
    *(int *)((char *)&g_game + 0x2D7C4) += block->m_wins[1];
}

// FUNCTION: 0x000627b0
// The goal slot after `cur` whose goal car key is `key` (or key 4 = any); -1 = none.
// `plain` set: scan the whole goal table instead of the request's slot list (+0xE4, count +0x35C).
int __stdcall FindGoalSlot(CFrontEndRequest *req, int cur, int key, bool plain)
{
    CONV_STACK(req); CONV_STACK(cur);
    if (plain) {
        for (int i = cur + 1; i < 20; i++)
            if (g_goalCarTable[i] == key || key == 4)
                return i;
    } else {
        int n = *(signed char *)((char *)req + 0x35C);
        int i = 0;
        if (i < n) {
            const int *p = (const int *)((char *)req + 0xE4);
            do {
                int v = *p;
                if (v != -1 && v > cur && (g_goalCarTable[v] == key || key == 4))
                    return ((const int *)((char *)req + 0xE4))[i];
                i++; p++;
            } while (i < n);
        }
    }
    return -1;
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

// FUNCTION: 0x00061f20
// Net game: when the table's state byte is 0xD and its flags are set, the state becomes 0xB, 10 or
// 12 by comparing the local racer's counter with the last known player's slot (table = EBX).
void Func_61F20(char *table)
{
    if (table[0xDF] == 0xD && table[0xD8] && !table[0xD7] && table[0xD5]) {
        int id = -1;
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            if (g_netSession.m_players[i])
                id = *(int *)((char *)g_netSession.m_players[i] + 8);
        }
        SNetSlot *slot = g_netSession.FindSlot(id);
        if (slot && *((char *)*(void **)((char *)g_session + 0x1B8) + 0x73)) {
            int other = *(int *)((char *)slot + 0x40);
            if (g_73B938 > other)
                table[0xDF] = 0xB;
            else
                table[0xDF] = (g_73B938 < other) ? 12 : 10;
        }
    }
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

// FUNCTION: 0x00061370
// esc78: `movsx ecx,[mode]; dec ecx; je` is a one-case switch (the switch temp takes ECX); every if form put it in EDX.
// Layout and caption ids for the two-player screen: the pair of text ids depends on the mode
// (g_block73B8A0's first word) and the session flag is copied when a session exists.
void Func_61370(CFrontEndRequest *block)
{
    block->m_recordRows = 13;
    block->m_statRows = 9;
    block->m_statsTextId = 0xB19;
    char *sess = (char *)g_session + 8;
    if (sess)
        block->m_E0 = sess[0x78];
    int t0, t1, t2;
    switch (*(short *)&g_block73B8A0) {
    case 1:
        t0 = 0x32A; t1 = 0x32C; t2 = 0x32E;
        block->m_headingStyle = 1;
        block->m_medal = 0;
        break;
    default:
        t0 = 0x32B; t1 = 0x32D; t2 = 0x32F;
        block->m_headingStyle = 4;
        break;
    }
    block->m_title = g_textBank->strings[t0];
    if (t1 < 0xF90)
        block->m_heading = g_textBank->strings[t1];
    if (t2 < 0xF90)
        block->m_caption = g_textBank->strings[t2];
}

// FUNCTION: 0x00061b20
// Resets the menu-selection block to its start-up values (request=EAX).
void ResetFrontEndRequest(CFrontEndRequest *request)
{
    request->m_title = 0;
    request->m_heading = 0;
    request->m_caption = 0;
    request->m_headingStyle = 4;
    request->m_resultTextId = 0x370;
    request->m_statsTextId = 0x36F;
    request->m_placeTextId = 0x354;
    request->m_recordRows = 0;
    request->m_statRows = 0;
    request->m_promptRows = 0;
    request->m_medal = 3;
    request->m_seriesMedal = 3;
    request->m_CC = 3;
    request->m_inSeries = false;
    request->m_grandPrix = false;
    request->m_moreRounds = false;
    request->m_onlinePending = false;
    request->m_D4 = false;
    request->m_twoPlayers = false;
    request->m_online = false;
    request->m_crashParty = false;
    request->m_crashEvent = false;
    request->m_teams = false;
    request->m_DA = false;
    request->m_round = 1;
    request->m_numRounds = 1;
    request->m_player = 0;
    request->m_numNewEvents = 0;
    request->m_titleStyle = 5;
    request->m_E0 = 0;
    *(short *)request->m_wins = 0;                      // the two and the four below in one store each, as the game
    *(int *)request->m_pointRows = 0x01010101;
    request->m_398 = -1;
    request->m_dirty = false;
}

static inline bool IsTeamModeSession_61E40()
{
    if (!g_session)
        return false;
    char *m = *(char **)((char *)g_session + 0x1B8);
    if (m == (char *)&g_game + 0x2DB54 || m == (char *)&g_game + 0x2DC04 || m == g_modeA)
        return true;
    return false;
}

// FUNCTION: 0x00061e40
// Caches session-dependent flags in the request block (this=ESI).
void CFrontEndRequest::Func_61E40()
{
    CB3GameMode *mode = *(CB3GameMode **)((char *)g_session + 0x1B8);
    m_inSeries = *(void **)((char *)g_session + 0x1BC) == (void *)&g_game.series;
    m_twoPlayers = ((g_session && (void *)g_session == (void *)&g_special) || mode->V39() || mode->V40()) ? 1 : 0;
    m_online = g_fe_5A3759;
    m_onlinePending = m_online;
    bool b;
    if (!g_session)
        b = false;
    else {
        CB3GameMode *gm = *(CB3GameMode **)((char *)g_session + 0x1B8);
        if (!gm)
            b = false;
        else
            b = gm->V38();
    }
    m_crashParty = b;
    m_teams = IsTeamModeSession_61E40();
    m_totalsOnly = 1;
}

extern float g_fe_557870;               // 0x00557870 (float scale factor; placeholder name)
extern float g_fe_5592C8;               // 0x005592C8 (float scale factor; placeholder name)
bool HudLoadSignTextures();             // 0x4DD00 (src/hud/hudsigns.cpp; the result is unused here)

// FUNCTION: 0x00063590
// Resets the front-end sprite view and root node scale, reloads the HUD slot textures and the
// request block (this=ESI).
bool CFeObject::Func_63590()
{
    char *c = (char *)this;
    ((CHudView *)(c + 0x1A0))->Reset();
    float *root = *(float **)(c + 0x1B4);
    root[0] = 0.0f;
    root[1] = 0.0f;
    root[2] = 1.0f;
    root[3] = 1.0f;
    root[4] = 1.0f;
    root[5] = 1.0f;
    root[6] = 1.0f;
    root[7] = 1.0f;
    float sx = g_fe_557870 * 578.0f;
    sx = sx * 2.44140625e-6f;
    float sy = g_fe_5592C8 * 448.0f;
    sy = sy * 4.3402778e-6f;
    CVec2 scale(sx, sy);
    *(CVec2 *)(root + 2) = scale;
    LoadHudSlotTextures((SCarSlotTextures *)&g_carSlots);
    HudLoadSignTextures();
    *(int *)(c + 0x1E4) = 6;
    *(int *)(c + 0x1F4) = 0x17;
    char *buf = c + 0x1F8;
    *(char **)(buf + 0x1800) = buf;
    memset(buf, 0, 0x1800);
    ResetFrontEndRequest(&g_frontEndRequest);
    return true;
}

// FUNCTION: 0x00061930
// Layout and caption ids for the mode that ranks the local racer (first-place / last-place texts):
// the rank (1.. numRacers, or 1 when the racer has no place yet) picks the mode pair and the three ids.
void Func_61930(CFrontEndRequest *block)
{
    block->m_recordRows = 13;
    block->m_statRows = 9;
    block->m_statsTextId = 0x9B5;
    short place = *(short *)((char *)&g_raceState.racerPool[0] + 0x16D2);
    int rank = 1;
    if (place != -1)
        rank = g_raceState.numRacers - place + 1;
    int t1, t2;
    switch (rank) {
    case 1:
        t1 = 0x328;
        t2 = 0x315;
        block->m_headingStyle = 1;
        block->m_medal = 0;
        break;
    case 2:
        t1 = 0x329;
        t2 = 0x316;
        block->m_headingStyle = 2;
        block->m_medal = 1;
        break;
    case 3:
        t1 = 0x329;
        t2 = 0x317;
        block->m_headingStyle = 3;
        block->m_medal = 2;
        break;
    default:
        t1 = 0x329;
        t2 = 0x318;
        block->m_headingStyle = 4;
        break;
    }
    int t0 = rank + 0x30C;
    if (t0 < 0xF90)
        block->m_title = g_textBank->strings[t0];
    if (t1 < 0xF90)
        block->m_heading = g_textBank->strings[t1];
    if (t2 < 0xF90)
        block->m_caption = g_textBank->strings[t2];
}

// FUNCTION: 0x00061bf0
// Resets the request's per-session state (only when the reset flag at +0x39D is set): the two
// seven-entry tables, the profile counters, the -1 list heads and the twelve "unlocked" slots.
void Func_61BF0(CFrontEndRequest *request)
{
    if (!request->m_awardsShown)
        return;
    SProfileRecord *profile = g_profile;
    int *entry = request->m_prevTotals;             // [-7] = the same entry of m_totals
    for (char count = 4; count; count--, entry++) {
        entry[-7] = 0;
        entry[0] = 0;
    }
    entry = request->m_prevTotals + 4;
    for (char count = 3; count; count--, entry++) {
        entry[-7] = 0;
        entry[0] = 0;
    }
    request->m_60 = 0;
    request->m_64 = 0;
    if (profile == 0) {
        request->m_prevPoints = 0;
        request->m_prevTakedowns = 0;
        request->m_prevCrashTotal = 0;
    } else {
        request->m_prevPoints = *(int *)((char *)profile + 0x40);
        request->m_prevTakedowns = *(int *)((char *)profile + 0x200) + g_calculatedData.m_offlineTakedowns;
        request->m_prevCrashTotal = *(int *)((char *)profile + 0x44);
    }
    request->m_listA[0] = -1;
    request->m_list0[0] = -1;
    request->m_list1[0] = -1;
    request->m_list2[0] = -1;
    request->m_list3[0] = -1;
    request->m_list7[0] = -1;
    request->m_list4[0] = -1;
    request->m_list5[0] = -1;
    request->m_list6[0] = -1;
    request->m_crashFactor = 9;
    request->m_totalsRound = 1;
    request->m_countsForProfile = false;
    request->m_newRecord = false;
    request->m_onlineRaceDone = false;
    request->m_onlineCrashDone = false;
    request->m_awardsShown = false;
    for (int slot = 0; slot < 12; slot++) {
        request->m_count[slot] = 1;
        request->m_used[slot] = 1;
    }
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
extern CLock g_lsTexLocks[9];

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
        m_table = (CPackedTable *)g_lsTexLocks[8].TryAcquire(g_localOwnerId);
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
        g_lsTexLocks[8].busy = 2;
        *(int *)((char *)this + 0x6B4) = 5;
    }
    // fall through
    case 5:
        for (int slot = 0; slot < 8; slot++) {
            if (!m_tex[slot]) {
                m_tex[slot] = (CPackedTexture *)g_lsTexLocks[slot].TryAcquire(g_localOwnerId);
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

// FUNCTION: 0x00061cf0
// Refreshes the load screen block's running totals: from the race state when `fromRace`, else
// shifts the previous totals and adds the new increments from the race state.
void Func_61CF0(bool fromRace, CFrontEndRequest *block)
{
    if (fromRace) {
        unsigned char flags = *(unsigned char *)(((char *)& g_raceState) + 0x17B0);
        int kind;
        if (1 & flags) {
            kind = 4;
        } else if (g_breakerState.m_4fa) {
            kind = 9;
        } else if (flags & 4) {
            kind = 6;
        } else {
            if ((flags & 2) != 2)
                kind = 9;
            else
                kind = ((flags & 2) != 2) ? 9 : 5;
        }
        block->m_crashFactor = kind;
        block->m_60 = *(int *)(((char *)& g_raceState) + 0x17A0);
        block->m_64 = *(int *)(((char *)& g_raceState) + 0x17AC);
        block->m_onlineCrashDone = block->m_online;
    } else {
        if (block->m_round == 1) {
            for (char slot = 0; slot < 4; slot++)
                block->m_totals[slot] = 0;
            for (char slot = 4; slot < 7; slot++)
                block->m_totals[slot] = 0;
        } else if (block->m_totalsRound == block->m_round) {
            {
                char slot = 0;
                while (slot < 4) {
                    block->m_totals[slot] = block->m_prevTotals[slot];
                    slot++;
                }
            }
            {
                char slot = 4;
                while (slot < 7) {
                    block->m_totals[slot] = block->m_prevTotals[slot];
                    slot++;
                }
            }
        }
        const int *increments = (const int *)(((char *)& g_raceState) + 0x17C8);
        for (char slot = 0; slot < 4; slot++) {
            int *totals = block->m_totals;
            int previous = totals[slot];
            block->m_prevTotals[slot] = previous;
            block->m_totals[slot] = previous + increments[slot];
        }
        for (char slot = 4; slot < 7; slot++) {
            int previous = block->m_totals[slot];
            block->m_prevTotals[slot] = previous;
            block->m_totals[slot] = previous + increments[slot];
        }
        block->m_totalsRound = block->m_round;
        block->m_onlineRaceDone = block->m_online;
    }
}

// The session object's slot 6 (see CTask in gamemodes/task.h): the lap/round count.
struct CSessionIface
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5();
    virtual int  S6();
};

// FUNCTION: 0x00060dc0
// Fills in the load screen block's lap/progress counters (current, total, flags) and layout offsets.
void Func_60DC0(CFrontEndRequest *block)
{
    block->m_D4 = true;
    if (block->m_online) {
        CB3GameMode *mode = *(CB3GameMode **)((char *)g_session + 0x1B8);
        block->m_round = (signed char)mode->V62();
        CSessionIface *session = (CSessionIface *)g_session;
        signed char total = (signed char)session->S6();
        block->m_numRounds = total;
        block->m_DA = true;
        block->m_moreRounds = block->m_round < total;
    } else {
        if (g_game.lapCounter.IsOnLastLap()) {
            block->m_DA = true;
            block->m_moreRounds = g_game.lapCounter.lap[0] + 1 < g_game.lapCounter.numLaps[0];
        } else {
            block->m_moreRounds = true;
        }
        block->m_round = g_game.lapCounter.lap[0] + 1;
        block->m_numRounds = g_game.lapCounter.numLaps[0];
        block->m_player = g_game.lapCounter.lap[1];
    }
    block->m_statsTextId = 0x9B9;
    block->m_statRows = 0x70;
    block->m_resultTextId = 0x371 + (block->m_moreRounds ? 0x649 : 0);
    if (block->m_teams) {
        unsigned char doubled = block->m_player;
        doubled <<= 1;
        block->m_statRows = 0x170;
        block->m_player = doubled;
    } else {
        block->m_statRows = 0xF0;
    }
    if (block->m_moreRounds || !block->m_DA)
        block->m_promptRows = 0;
}

// FUNCTION: 0x00060f60
// Result layout of the versus/online block: how the local score compares with the other side picks the
// flags (m_wins[0]/m_wins[1], added to g_game's win counters) and, offline with one side done, the state byte.
void Func_60F60(CFrontEndRequest *block)
{
    char *opponentPool = 0;
    block->m_statRows = 0x70;
    if (block->m_online) {
        int localId = -1;
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            if (g_netSession.m_players[i])
                localId = *(int *)((char *)g_netSession.m_players[i] + 8);
        }
        int slot = 0;
        for (; slot < g_netSession.m_numSlots; slot++) {
            if (localId == g_netSession.m_slots[slot].id)
                break;
        }
        if (block->m_teams)
            block->m_statRows = 0x170;
    } else {
        opponentPool = (char *)&g_raceState.racerPool[1] + 0x16D0;
        if (!block->m_teams) {
            int myScore = g_73B938;
            int theirScore = *(int *)((char *)&g_raceState.racerPool[1] + 0x1768);
            if (myScore > theirScore) {
                block->m_wins[0] = 1;
                block->m_wins[1] = 0;
            } else if (myScore < theirScore) {
                block->m_wins[0] = 0;
                block->m_wins[1] = 1;
            } else {
                block->m_wins[0] = 1;
                block->m_wins[1] = 1;
            }
            *(int *)((char *)&g_game + 0x2D7C0) += block->m_wins[0];
            *(int *)((char *)&g_game + 0x2D7C4) += block->m_wins[1];
        }
        if (block->m_teams)
            block->m_recordRows = 0x20;
    }
    block->m_D4 = true;
    if (block->m_teams) {
        block->m_statsTextId = 0x9B7;
        return;
    }
    block->m_statsTextId = 0x9B6;
    if (block->m_online) {
        if (!block->m_moreRounds) {
            block->m_titleStyle = 0xD;
            Func_61F20((char *)block);
        }
    } else {
        int theirScore = *(int *)(opponentPool + 0x98);
        if (g_73B938 > theirScore)
            block->m_titleStyle = 0xB;
        else
            block->m_titleStyle = (g_73B938 < theirScore) ? 12 : 10;
    }
    int flags = block->m_statRows;
    block->m_statRows = flags | 0x80;
}

// FUNCTION: 0x000611f0
// Fills the series results screen: the stage reached against the series length picks the title, caption
// and button texts (ids below 0xF90 are looked up in the text bank).
void Func_611F0(CFrontEndRequest *block)
{
    block->m_DA = true;
    block->m_round = *(signed char *)&g_game.series.stage + 1;
    int stageCount = *(int *)(*(char **)((char *)&g_game.series + 8) + 0x38);
    block->m_numRounds = stageCount;
    block->m_moreRounds = block->m_round < block->m_numRounds;
    block->m_recordRows = 0xD;
    int headingId;
    if (*(short *)&g_block73B8A0 == 6) {
        headingId = 0x324;
        block->m_headingStyle = 4;
    } else {
        headingId = 0x34A;
        block->m_headingStyle = 1;
    }
    int place = *(short *)&g_block73B8A0;
    int titleId = g_73B8A8;
    int captionId = place + 0x34E;
    if (titleId == 2)
        titleId = 0x257;
    else
        titleId = place + 0x30C;
    if (block->m_moreRounds) {
        block->m_promptRows = 0xF;
        block->m_statsTextId = 0x9BB;
    } else {
        int racerCount = g_raceState.numRacers;
        int firstUnfinished = 0;
        block->m_statsTextId = 0x9B8;
        block->m_resultTextId = 0x371;
        block->m_promptRows = 1;
        block->m_statRows = 9;
        for (; firstUnfinished < racerCount; firstUnfinished++) {
            if (!*((unsigned char *)&g_game.series + 0x44 + firstUnfinished))
                break;
        }
        switch (firstUnfinished) {
        case 0:
            block->m_seriesMedal = 0;
            break;
        case 1:
            block->m_seriesMedal = 1;
            break;
        case 2:
            block->m_seriesMedal = 2;
            break;
        default:
            block->m_seriesMedal = 3;
            break;
        }
        block->m_placeTextId = firstUnfinished + 0x30D;
        block->m_titleStyle = 3;
    }
    if (titleId < 0xF90)
        block->m_title = g_textBank->strings[titleId];
    if (headingId < 0xF90)
        block->m_heading = g_textBank->strings[headingId];
    if (captionId < 0xF90)
        block->m_caption = g_textBank->strings[captionId];
}

// p566: Func_60570 below is harness-visible (the B3_MVP guard is gone).
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"

extern char g_feViewMem464730[];               // 0x00464730 (the front-end sprite view's memory)
#include "core/vec4init.h"
extern SVec4Init g_feColourScale3FFE70Data;  // 0x003FFE70 (1/255, 1/255, 1/255, 1)
#define g_feColourScale3FFE70 ((CVec4 &)g_feColourScale3FFE70Data)
#define g_fe559668 IN_OBJECT(g_screenMgr, 0x2d8, int *)  // 0x00559668
#define g_fe55966C IN_OBJECT(g_screenMgr, 0x2dc, int *)  // 0x0055966C
// Links a widget into the front-end widget list and gives it `layers` sprite layers (the inline CFeWidget::Register,
// on a raw widget address: +4 next, +8 first layer, +0xA active, +0xB).
static __forceinline void FeRegisterWidget(char *w, int layers)
{
    *(bool *)(w + 0xA) = false;
    *(bool *)(w + 0xB) = false;
    *(short *)(w + 8) = (short)g_feNextLayer;
    g_feNextLayer += layers;
    *(CFeWidget **)(w + 4) = g_feWidgets;
    g_feWidgets = (CFeWidget *)w;
}

// FUNCTION: 0x00060570 Func_60570
// (mgr=EDI; matched in the ddc project.)
// Initialises the 45 front-end widgets of g_widgetMgr: each one is linked into g_feWidgets (0x557A58) with its run of
// sprite layers from g_feNextLayer (0x557A54), either by its own Init or inline here, and its handles are cleared.
// Without it every widget has layer 0 and CFeFade::Reset (0x63670) finds no widget to release.
void Func_60570(CWidgetMgr *mgr)
{
    char *m = (char *)mgr;
    char *w;
    ((C_vt_003AB478 *)&mgr->m_w0000)->Init();
    FeRegisterWidget(m + 0x7580, 1);
    mgr->m_w0070.Init();
    w = m + 0x5d60;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0x20) = 0;
    *(int *)(w + 0x30) = 0;
    *(int *)(w + 0x34) = 0;
    *(int *)(w + 0x38) = 0;
    *(int *)(w + 0x3c) = 0;
    *(int *)(w + 0x40) = 0;
    *(int *)(w + 0x44) = 0;
    *(int *)(w + 0x48) = 0;
    *(int *)(w + 0x4c) = 0;
    *(int *)(w + 0x50) = 0;
    mgr->m_w60C0.Init();
    w = m + 0xa60;
    FeRegisterWidget(w, 1);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x10) = 0;
    w = m + 0xa7c;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x18) = 0;
    w = m + 0x4160;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0x864) = 0;
    *(int *)(w + 0x860) = 0;
    *(int *)(w + 0x868) = 0;
    mgr->m_w61C0.Init();
    w = m + 0xa98;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x18) = 0;
    mgr->m_w5B58.Init();
    w = m + 0x6ed0;
    FeRegisterWidget(w, 1);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x18) = 0;
    mgr->m_w0AC4.Init();
    mgr->m_w0C8C.Init();
    mgr->m_w0B9C.Init();
    FeRegisterWidget(m + 0xce8, 1);
    w = m + 0xd08;
    FeRegisterWidget(w, 1);
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x20) = 0;
    *(int *)(w + 0x18) = 0;
    *(int *)(w + 0x1c) = 0;
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    FeRegisterWidget(m + 0xf08, 2);
    w = m + 0xe38;
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    FeRegisterWidget(w, 1);
    mgr->m_w4B00.Init();
    w = m + 0x68f0;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0x88) = 0;
    *(int *)(w + 0x8c) = 0;
    w = m + 0x49d0;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0xc) = 0;
    w = m + 0x4a10;
    FeRegisterWidget(w, 1);
    *(int *)(w + 0x14) = 0;
    w = m + 0x5a80;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0x30) = 0;
    w = m + 0x4bf0;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0xe70) = 0;
    *(int *)(w + 0xe6c) = 0;
    w = m + 0x4a30;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0x30) = 0;
    *(int *)(w + 0x34) = 0;
    w = m + 0x4a70;
    *(int *)(w + 0x18) = 0;
    *(int *)(w + 0x1c) = 0;
    FeRegisterWidget(w, 2);
    FeRegisterWidget(m + 0x6078, 1);
    mgr->m_w5AD0.Init();
    mgr->m_w6428.Init();
    w = m + 0x6548;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0xd4) = 1;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x1c) = 0;
    *(int *)(w + 0x28) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x20) = 0;
    *(int *)(w + 0x2c) = 0;
    *(int *)(w + 0x18) = 0;
    *(int *)(w + 0x24) = 0;
    *(int *)(w + 0x30) = 0;
    mgr->m_w6620.Init();
    w = m + 0x5d20;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x18) = 0;
    w = m + 0xf40;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0x48) = 0;
    *(int *)(w + 0x4c) = 0;
    w = m + 0x4ad0;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x18) = 0;
    *(int *)(w + 0x1c) = 0;
    *(int *)(w + 0x20) = 0;
    *(int *)(w + 0x24) = 0;
    *(int *)(w + 0x28) = 0;
    FeRegisterWidget(m + 0x4aa0, 2);
    w = m + 0x4aa0;
    *(int *)(w + 0x18) = 0;
    *(int *)(w + 0x20) = 0;
    *(int *)(w + 0x24) = 0;
    *(int *)(w + 0x1c) = 0;
    *(int *)(w + 0x28) = 0;
    *(int *)(w + 0x2c) = 0;
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    w = m + 0x5b3c;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x18) = 0;
    mgr->m_w0D80.Init();
    FeRegisterWidget(m + 0x6468, 2);
    FeRegisterWidget(m + 0x6828, 1);
    FeRegisterWidget(m + 0x6868, 2);
    w = m + 0x6ef0;
    FeRegisterWidget(w, 1);
    *(int *)(w + 0x680) = 0;
    *(int *)(w + 0x684) = 0;
    *(int *)(w + 0x688) = 0;
    w = m + 0x7634;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0x18) = 0;
    w = m + 0xe70;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0x80) = 0;
    *(int *)(w + 0x84) = 0;
    mgr->m_w5E20.Init();
}

// (CFeFade::Func_63050 below is harness-visible since p561; Func_60570 since p566)
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"
extern char g_feViewMem464730[];               // 0x00464730 (the front-end sprite view's memory)
extern SVec4Init g_feColourScale3FFE70Data;  // 0x003FFE70 (1/255, 1/255, 1/255, 1)
#define g_feColourScale3FFE70 ((CVec4 &)g_feColourScale3FFE70Data)
#define g_fe559668 IN_OBJECT(g_screenMgr, 0x2d8, int *)  // 0x00559668
#define g_fe55966C IN_OBJECT(g_screenMgr, 0x2dc, int *)  // 0x0055966C
void Func_60570(CWidgetMgr *mgr);              // 0x00060570 (MVP draft above, unresolved in the harness)

static inline void SetColour(CVec4 &c, float r, float g, float b, float a)
{
    c.x = r;
    c.y = g;
    c.z = b;
    c.w = a;
}

static __forceinline void SetColourF(CVec4 &c, const float &r, const float &g, const float &b, const float &a)
{
    c.x = r;
    c.y = g;
    c.z = b;
    c.w = a;
}

static inline void SetColourP(CVec4 *c, float r, float g, float b, float a)
{
    c->x = r;
    c->y = g;
    c->z = b;
    c->w = a;
}

static inline void SetColourI(CVec4 &c, int r, int g, int b, float a)
{
    c.x = (float)r;
    c.y = (float)g;
    c.z = (float)b;
    c.w = a;
}

// g21: the __m128 product lives in an inline helper. Written in Func_63050's own body it is an aligned
// temporary there (deleted, no `and esp`), and that takes EBX away as a parameter register from everything
// below the function in the whole-program link (esc57): CPool::Init 0x1BEF30 through InitSpriteView.
static inline void MulColour(CVec4 &c, const CVec4 &scale)
{
    c.v = _mm_mul_ps(c.v, scale.v);
}

// g22: g_fe559668 / g_fe55966C (written here only, never read in the image) are exported in the whole-program
// link (config/data_cppescape.csv), as the harness driver escapes them: with unescaped globals the epilogue's
// `pop edi` rises above the four tail stores (score 8); escaped, it stays below the two global stores as in the
// game (relink g22_a: MATCH, 0 lost).
// FUNCTION: 0x00063050 ?Func_63050@CFeFade@@
// (matched esc293 with InitSpriteView declared `__stdcall (nodeCount, totalSize, ...)`, unpinned. History: score 2: only the InitSpriteView ECX/EDX set-up order; esc268: MATCH in a scratch harness with InitSpriteView declared `__stdcall (nodeCount, totalSize, view, numPools, layers, mem)` (unpinned, body homing totalSize=ECX, nodeCount=EDX): the game sets ECX up first at all 3 call sites (0x15C85, 0x52849, 0x63062), i.e. totalSize is declared after nodeCount; waits on the twod.h/render2d_006 declaration change)
// Front-end start-up (this = g_feFade 0x557880, ESI): the sprite view at +0x1A0, the 26 front-end
// colours (0..255 RGB, scaled to 0..1 by 0x3FFE70), the glyph UVs and the widget manager.
void CFeFade::Func_63050()
{
    char *c = (char *)this;
    InitSpriteView(0x64, 0x3000, (CSpriteView *)(c + 0x1A0), 0x77, 0xF, g_feViewMem464730);
    CVec4 *col = (CVec4 *)c;
    *(int *)(c + 0x1E4) = 6;
    SetColour(col[0], 175.0f, 210.0f, 255.0f, 1.0f);
    *(float *)(c + 0x1DC) = 0.0f;
    *(int *)(c + 0x1F0) = 0;
    *(int *)(c + 0x1D8) = 0;
    c[0x19FF] = 0;
    SetColour(col[1], 212.0f, 231.0f, 255.0f, 1.0f);
    SetColour(col[2], 175.0f, 210.0f, 255.0f, 0.4f);
    SetColour(col[3], 88.0f, 147.0f, 180.0f, 1.0f);
    SetColour(col[4], 193.0f, 239.0f, 255.0f, 1.0f);
    SetColour(col[5], 36.0f, 62.0f, 78.0f, 1.0f);
    SetColour(col[6], 254.0f, 254.0f, 248.0f, 1.0f);
    SetColour(col[7], 106.0f, 79.0f, 7.0f, 1.0f);
    SetColour(col[8], 248.0f, 245.0f, 251.0f, 1.0f);
    SetColour(col[9], 129.0f, 138.0f, 152.0f, 1.0f);
    SetColour(col[10], 209.0f, 202.0f, 157.0f, 1.0f);
    SetColour(col[11], 160.0f, 101.0f, 10.0f, 1.0f);
    SetColour(col[18], 90.0f, 153.0f, 192.0f, 1.0f);
    SetColour(col[19], 34.0f, 42.0f, 53.0f, 1.0f);
    SetColour(col[20], 17.0f, 36.0f, 64.0f, 1.0f);
    SetColour(col[21], 54.0f, 89.0f, 145.0f, 1.0f);
    SetColour(col[22], 255.0f, 180.0f, 73.0f, 1.0f);
    SetColour(col[23], 255.0f, 106.0f, 32.0f, 1.0f);
    SetColour(col[12], 12.0f, 15.0f, 26.0f, 1.0f);
    SetColour(col[13], 90.0f, 153.0f, 192.0f, 1.0f);
    SetColour(col[14], 45.0f, 77.5f, 96.0f, 1.0f);
    SetColour(col[15], 128.0f, 128.0f, 128.0f, 0.2f);
    SetColour(col[16], 0.0f, 0.0f, 0.0f, 1.0f);
    SetColour(col[17], 255.0f, 255.0f, 255.0f, 1.0f);
    SetColour(col[24], 255.0f, 210.0f, 0.0f, 1.0f);
    SetColour(col[25], 255.0f, 0.0f, 0.0f, 1.0f);
    for (int i = 0; i < 26; i++)
        MulColour(col[i], g_feColourScale3FFE70);
    InitFeGlyphUvs();
    Func_60570(&g_widgetMgr);
    c[0x19FD] = 0;
    c[0x19FE] = 0;
    g_fe559668 = 0;
    g_fe55966C = 0;
    *(int *)(c + 0x1F4) = 1;
}

// ---- mvp_loop52: the end-of-race request (race finish -> results screen) ----
struct SRecords;
bool __stdcall SubmitRaceRecords(SRecords *records, int flags, bool twoPlayers);       // 0x1EE80 (profile_002)
void SelectEventOrVehicle(int level, SProfileRecord *record);                          // 0x1DFC0 (profile_001)
void __stdcall Profile_1B820(int amount, SProfileRecord *record, CgsID car, CgsID track, bool flag);  // 0x1B820
void AddClamped(SProfileRecord *record, int amount);                                   // 0x1B6F0
void MarkGoals(SProfileRecord *record, const unsigned *mask);                          // 0x1BC90
extern int g_44D670;                    // 0x0044D670 (SubmitRaceRecords' result code)
#define g_teamRules2 IN_OBJECT(g_game, 0x2db54, CB3GameMode *)  // 0x004D4CF4 (g_game+0x2DB54)
#define g_modeNoGoalsB IN_OBJECT(g_game, 0x2dbac, CB3GameMode *)  // 0x004D4D4C (g_game+0x2DBAC)
#define g_teamRules3 IN_OBJECT(g_game, 0x2dc5c, CB3GameMode *)  // 0x004D4DFC (g_game+0x2DC5C)

// FUNCTION: 0x00061fc0
// (w25b 126 -> MATCH: the track is one CgsID read once and handed to ProfileAdd as its two halves, declared before
// `before`; Func_61CF0's flag is read as a bool; earlier: esc607 SubmitRaceRecords stand-in conventions, esc518 level
// switch, bool flag reads)
// The race is over (C_vt_003A9D50::Func_26D30 and the other mode slot-2 bodies, request = g_frontEndRequest):
// resets the request block, picks the results layout by the mode's kind (slot 12) and the block's flags,
// submits the race to the records, and (unless the race is the special link or a no-goals mode) credits the
// finished race (racerPool[0]'s result copy at +0x16D0) to the profile, then rebuilds the menu lists.
void __stdcall Func_61FC0(const void *request)
{
    CFrontEndRequest *req = (CFrontEndRequest *)request;
    CLink *cur = g_game.current;
    CB3GameMode *mode = cur->mode;
    ResetFrontEndRequest(req);
    req->Func_61E40();
    req->m_totalsOnly = false;
    int kind = mode->V12();
    if (req->m_online)
        req->m_promptRows = 9;
    else
        req->m_promptRows = 3;
    switch (kind) {
    case 0:
        req->m_crashEvent = true;
        if (req->m_crashParty)
            Func_60DC0(req);
        else if (req->m_twoPlayers)
            Func_60F60(req);
        else
            Func_60EE0(req);
        break;
    case 2:
        Func_610D0(req);
        break;
    case 1:
        if (req->m_inSeries) {
            int t = *(int *)(*(char **)((char *)&g_game.series + 8) + 0x30);
            switch (t) {
            case 1:
                Func_61420(req);
                break;
            case 2:
                req->m_grandPrix = true;
                Func_611F0(req);
                break;
            case 8:
                Func_61370(req);
                break;
            }
        } else if (req->m_twoPlayers)
            Func_61A20(req);
        else
            Func_61420(req);
        break;
    case 3:
        if (req->m_online)
            Func_615D0(req);
        else if (req->m_twoPlayers)
            Func_61AA0(req);
        else
            Func_617D0(req);
        break;
    case 4:
        Func_61930(req);
        break;
    }
    bool submitted = SubmitRaceRecords((SRecords *)&g_progress, req->m_recordRows, req->m_twoPlayers);
    req->m_newRecord = (submitted || req->m_newRecord) ? 1 : 0;
    req->m_CC = g_44D670;
    if (req->m_inSeries) {
        int v = req->m_grandPrix ? req->m_seriesMedal : req->m_medal;
        int level;
        switch (v) {
        case 0:
            level = 3;
            break;
        case 1:
            level = 2;
            break;
        case 2:
            level = 1;
            break;
        default:
            level = 0;
            break;
        }
        SelectEventOrVehicle(level, g_profile);
    }
    SProfileRecord *prof = g_profile;
    char *p = (char *)prof;
    CLink *link = g_game.current;
    CB3GameMode *m2 = link->mode;
    bool counted = !(link == &g_special || m2 == &g_teamRules2 || m2 == &g_modeNoGoalsB
                     || m2 == &g_teamRules3);
    req->m_countsForProfile = counted;
    if (counted) {
        CgsID track = *(const CgsID *)((char *)cur + 8);
        int before = g_calculatedData.m_numEventsUnlocked + g_calculatedData.m_numCrashesUnlocked;
        char *racer = (char *)&g_raceState.racerPool[0];
        char *res = racer + 0x16D0;
        if (req->m_crashEvent) {
            if (req->m_online && req->m_twoPlayers)
                req->m_dirty = true;
            else
                ProfileAdd(*(int *)(res + 0x98), prof, (int)track, (int)(track >> 32));
            if (req->m_online)
                ++*(int *)(p + 0x338);
            else
                ++*(int *)(p + 0x340);
        } else {
            CgsID car = *(const CgsID *)(racer + 0x1970);
            int idx = FindCarIndex(car);
            if (idx != -1)
                ++*(int *)(p + 0x48 + idx * 4);
            if (req->m_online)
                *(int *)(p + 0x208) += *(int *)(res + 0xA4);
            else
                *(int *)(p + 0x204) += *(int *)(res + 0xA4);
            prof->RecordBestB(*(float *)(res + 0x64), car, track);
            if (req->m_online)
                ++*(int *)(p + 0x334);
            else
                ++*(int *)(p + 0x33C);
            Profile_1B820(*(int *)(res + 0x68), prof, car, track, req->m_online);
            prof->RecordBestA(*(float *)(res + 0x5C), car, track);
            AddClamped(prof, *(int *)(res + 0x4C));
            MarkGoals(prof, (const unsigned *)res);
            if (req->m_grandPrix) {
                *(int *)((char *)&g_game + 0x2E0C0) += *(int *)(res + 0x4C);
                *(int *)((char *)&g_game + 0x2E0C4) += *(int *)(res + 0x68);
            }
        }
        ApplyProfile(prof);
        req->m_numNewEvents = (signed char)(g_calculatedData.m_numEventsUnlocked - before + g_calculatedData.m_numCrashesUnlocked);
        Func_61CF0(req->m_crashEvent, req);
    } else
        memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
    for (int i = 0; i < 12; i++)
        req->m_used[i] = req->m_count[i];
    RefreshMenuLists(req);
    int n = 0;
    for (int i = 0; i < 12; i++) {
        n += req->m_count[i];
        if (i <= 8)
            n--;
    }
    if ((!req->m_grandPrix || !req->m_moreRounds) && n > 0)
        req->m_promptRows &= ~6;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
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
CLock g_lsTexLocks[9];                                   // 0x003F9D34
SVec4Init g_feColourScale3FFE70Data = { 0.003921569f, 0.003921569f, 0.003921569f, 1.0f }; // 0x003FFE70
char g_feViewMem464730[12288];                           // 0x00464730
CFeFade g_feFade;                                        // 0x00557880
CVec4 g_feColourSelected;                                // 0x00557890
CVec4 g_feColourHighlight;                               // 0x005578A0
CVec4 g_fe_5578B0;                                       // 0x005578B0
CVec4 g_feTextColour;                                    // 0x005578C0
CVec4 g_feTextColour2;                                   // 0x005578D0
CVec4 g_feFadeColour1;                                   // 0x00557940
CVec4 g_feFadeColour2;                                   // 0x00557950
CVec4 g_feFadeColour3;                                   // 0x00557960
CVec4 g_fe557970;                                        // 0x00557970
CVec4 g_feListColour;                                    // 0x00557980
char g_feCameraTarget[16];                               // 0x00557990
CVec4 g_fePanelColourA;                                  // 0x005579A0
CVec4 g_fePanelColourB;                                  // 0x005579B0
CVec4 g_fePanelColourWide;                               // 0x005579D0
CFeTexDict g_feTexDict;                                  // 0x00557A20
void *g_feSprites557A50;                                 // 0x00557A50
int g_feNextLayer;                                       // 0x00557A54
CFeWidget *g_feWidgets;                                  // 0x00557A58
float g_feScreenTimer;                                   // 0x00557A5C
float g_fe_557A60;                                       // 0x00557A60
int g_feScreenPhase;                                     // 0x00557A64
int g_fe_557A68;                                         // 0x00557A68
int g_fe_557A6C;                                         // 0x00557A6C
void *g_feCurrentScreen;                                 // 0x00557A70
CFeStringPool g_feStrings;                               // 0x00557A78
unsigned short *g_feTextHeap;                            // 0x00559278
float g_fe_557870 = StartValue(640.0f);                  // 0x00557870
float g_fe_5592C8 = StartValue(480.0f);                  // 0x005592C8
bool g_feFlag_55927C;                                    // 0x0055927C
bool g_feFlag_55927D;                                    // 0x0055927D
bool g_feFlag_55927E;                                    // 0x0055927E
bool g_feFlag_55927F;                                    // 0x0055927F
float g_fe_557838 = StartValue(0.4f);                    // 0x00557838
float g_fe_557868 = 1.0f / g_fe_557838;                  // 0x00557868
float g_fe_557854 = StartValue(2.5f);                    // 0x00557854
// ==== end of data ====
