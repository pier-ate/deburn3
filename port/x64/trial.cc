// 64-bit trial of the PC port: runs unchanged functions of the game on real files of the disc and writes down everything they
// leave in memory. port/x64/trial.py builds this once as the 32-bit port is built and twice as 64-bit code, and compares.
//   1. CB3GameData::Prepare loads the events of a track: a virtual file reader, pointers in structures, files relocated in place
//   2. LoadTextBank: an array of pointers relocated in place, then every string followed
//   3. CB3HUDTakedowns through its base class: the table of a class of the game, text from 2
//   4. what the compiler has to get right for the rest of the game: function pointers in structures, static tables, qsort
// All objects that are compared lie in one arena at the same 32-bit address, so that equal pointers are equal bytes.
#include "world/eventdata.h"
#include "core/textbank.h"
#include "core/loadqueue.h"
#include "cg1/hddfile.h"
#include "game/memorymanager.h"
#include "game/memoryblock.h"
#include "gamemodes/memorymanagerxbox.h"
#include "track/texdict.h"
#include "camera/trackdata.h"
#include "camera/trackscene.h"
#include "hud/takedownswidget.h"
#include "frontend/feicons.h"
#include "render/graphicsmgr.h"

#include <new>
#include <stdio.h>
#include <string.h>

#include "trial_host.h"

static char *s_next;

static void *Take(int size)
{
    char *p = s_next;
    s_next += (size + 0xFFF) & ~0xFFF;
    return p;
}

static unsigned Hash(const void *p, int size)
{
    const unsigned char *b = (const unsigned char *)p;
    unsigned h = 2166136261u;
    for (int i = 0; i < size; i++)
        h = (h ^ b[i]) * 16777619u;
    return h;
}

// ---- 1: the event data ----
static char *s_file;
static int s_fileSize;

class CTrialReader : public CEventDataReader
{
public:
    CTrialReader() : m_at(0), m_calls(0) {}
    virtual void Open() {}
    virtual void Close() { m_calls += 1000; }
    virtual void Read(void *dest, int size)
    {
        int n = size < s_fileSize - m_at ? size : s_fileSize - m_at;
        memcpy(dest, s_file + m_at, n);
        m_at += size;
        m_calls++;
    }
    virtual void Write() {}
    virtual void Seek(__int64 offset, int whence) { m_at = (int)offset; m_calls++; }
    virtual void Update() {}
    virtual void Cancel() {}
    virtual int  Poll() { return 1; }

    int m_at, m_calls;
};
typedef char CheckSize_CTrialReader[sizeof(CTrialReader) == 12 ? 1 : -1];

static CTrialReader *s_reader;
CFile *CFileDevice::OpenFile(const char *, unsigned int) { return (CFile *)s_reader; }
CGtTexture *CTexDict::Find(const char *name) { return (CGtTexture *)Hash(name, (int)strlen(name)); }

static void TryTrack(const char *path)
{
    char *start = s_next;
    s_file = (char *)Take(0x400000);
    s_fileSize = HostLoad(path, s_file);
    const int count = *(int *)(s_file + 0x260);
    HostText(strrchr(path, '/') + 1);
    HostLog(": %d bytes, %d events\n", s_fileSize, count);
    for (int shared = 0; shared < 2; shared++) {
        for (int i = 0; i < count; i++) {
            char *mark = s_next;
            s_reader = new (Take(sizeof(CTrialReader))) CTrialReader;
            CB3GameData *e = (CB3GameData *)Take(sizeof(CB3GameData));
            CMemoryBlock &block = g_memoryManager.m_raceEventData;
            g_memoryManager.mode = MEMMODE_RACE;
            block.busy = 0;
            block.mode = -1;
            block.address = (int)s_next;
            e->m_trackSet = true;
            e->m_eventSet = true;
            e->m_sharedTraffic = shared != 0;
            e->m_loadStep = LOADSTEP_BEGIN;
            memcpy(e->m_eventId, s_file + 8 + i * 8, 8);
            bool done = false;
            int calls = 0;
            while (!done && calls < 100) {
                done = e->Prepare();
                calls++;
            }
            // follow the pointers that the game made: every road segment's points, every lane's points
            CTrackData *road = e->m_trackData;
            float sum = 0.0f;
            for (int k = 0; k < road->numEntries; k++)
                sum += *(float *)road->entries[k].points + *(float *)road->entries[k].distances;
            for (int k = 0; k < e->m_splines->numRecs; k++)
                sum += *(float *)e->m_splines->recs[k].a + *(float *)e->m_splines->recs[k].b;
            const int used = (int)((char *)road + e->m_header->trackSize - (char *)e->m_index);
            HostLog("event %d shared %d: done %d in %d, step %d, reads %d, %d segments, %d lanes, sum %08x, object %08x, tables %08x, block %d bytes %08x\n",
                    i, shared, done, calls, e->m_loadStep, s_reader->m_calls, road->numEntries, e->m_splines->numRecs,
                    *(unsigned *)&sum, Hash(e, sizeof(*e)), Hash(&g_trackDataTables, 40), used, Hash(e->m_index, used));
            memset(mark, 0, (char *)e->m_index + used - mark);
            s_next = mark;
        }
    }
    memset(start, 0, s_next - start);
    s_next = start;
}

// ---- 3: the widget ----
static void LogText(const char *what, const CVec2 *pos, float height, const unsigned short *text)
{
    HostText(what);
    HostLog(" at %.3f %.3f height %.3f '", pos->x, pos->y, height);
    for (; *text; text++)
        HostLog("%c", *text < 128 ? *text : '?');
    HostText("'\n");
}
void CFeSprite::SetText(const CVec2 *pos, const CVec2 *, const CVec4 *, const CVec4 *, float height, float, const unsigned short *text, unsigned char, float)
{
    LogText("  SetText", pos, height, text);
}
void CFeSpriteDef::SetupFontText(float height, CFont *, const CVec2 *anchor, const CVec2 *, const CVec4 *, const unsigned short *text, PFN_FeSpriteDraw)
{
    LogText("  SetupFontText", anchor, height, text);
}

static void TryWidget()
{
    CB3HUDManager *hud = (CB3HUDManager *)Take(sizeof(CB3HUDManager));
    CB3HUDTakedowns *w = new (Take(sizeof(CB3HUDTakedowns))) CB3HUDTakedowns;
    CHudSprite *sprites = (CHudSprite *)Take(sizeof(CHudSprite) * 4);
    CRaceProgress *progress = (CRaceProgress *)Take(sizeof(CRaceProgress));
    int *targets = (int *)Take(12);
    for (int i = 0; i < 4; i++)
        sprites[i].size = CVec2(40.0f + i, 10.0f + i);
    for (int i = 0; i < 3; i++)
        targets[i] = 3 * (i + 1);
    hud->players[0].view.pools = (CHudPoolRec *)Take(sizeof(CHudPoolRec) * 4);
    w->m_owner = hud;
    w->m_root = &sprites[0];
    w->m_label = &sprites[0];
    w->m_count = &sprites[1];
    w->m_next = &sprites[2];
    w->m_nextCount = &sprites[3];
    w->m_progress = progress;
    w->m_shownLevel = 4;
    g_graphicsManager.m_font = (CFont *)Take(0x1000);
    progress->takedownTargets = targets;
    progress->takedownMedal = 4;
    CB3HUDComponent *base = w;              // the game's HUD knows its widgets only so
    for (int frame = 0; frame < 120; frame++) {
        if (frame % 10 == 5)
            progress->takedowns++;
        w->m_showNext = frame >= 40;
        progress->time = (float)frame;
        if (frame == 60)
            progress->takedownMedal = 0;
        if (frame == 90)
            progress->takedownMedal = 1;
        base->Update(1.0f / 60.0f);
    }
    HostLog("widget %08x sprites %08x pools %08x\n", Hash((char *)w + 4, sizeof(*w) - 4), Hash(sprites, sizeof(CHudSprite) * 4),
            Hash(hud->players[0].view.pools, sizeof(CHudPoolRec) * 4));
}

// ---- 4: the compiler's part ----
struct SHandler
{
    int   before;
    int (*fn)(SHandler *self, int n);
    int   after;                            // spoiled if the function pointer is stored with 8 bytes
    const char *name;
};
typedef char CheckSize_SHandler[sizeof(SHandler) == 16 ? 1 : -1];
static int Twice(SHandler *self, int n) { return self->before + 2 * n; }
static int Thrice(SHandler *self, int n) { return self->after + 3 * n; }
static SHandler s_handlers[] = { { 1, Twice, 2, "twice" }, { 3, Thrice, 4, "thrice" }, { 5, 0, 6, 0 } };
static SHandler *s_order[] = { &s_handlers[1], &s_handlers[0], 0 };
static int ByAfter(const void *a, const void *b) { return ((const SHandler *)b)->after - ((const SHandler *)a)->after; }

static void TryCompiler()
{
    for (SHandler **h = s_order; *h; h++) {
        HostText((*h)->name);
        HostLog(" %d\n", (*h)->fn(*h, 10));
    }
    char text[40];
    sprintf(text, "%s and %s: %d\n", s_handlers[0].name, s_order[0]->name, 7);   // pointers through the `...`
    HostText(text);
    SHandler copy[3];                     // on the stack: its address goes through 4-byte pointers
    memcpy(copy, s_handlers, sizeof(copy));
    copy[2].fn = copy[0].fn;
    qsort(copy, 3, sizeof(SHandler), ByAfter);
    for (int i = 0; i < 3; i++)
        HostLog("%d %d %d %d\n", copy[i].before, copy[i].after, copy[i].fn(&copy[i], i), copy[i].name != 0);
}

// variables of the game's data image (trial_host.cc LoadImage), which hold pointers to other parts of it
extern const char *g_bankDir;
extern const char *g_ambGroup;
extern const char *g_eaTraxDir;
extern const char *g_gameDataFile;
extern const char *g_hudGroupAggr;

static void TryImage()
{
    const char **all[] = { &g_bankDir, &g_ambGroup, &g_eaTraxDir, &g_gameDataFile, &g_hudGroupAggr };
    for (int i = 0; i < 5; i++)
        HostLog("image %08x: %08x '%s'\n", (unsigned)(int)all[i], (unsigned)(int)*all[i], *all[i]);
    const char *old = g_bankDir;
    g_bankDir = g_ambGroup;             // written where the image has it
    HostLog("image now '%s'\n", *all[0]);
    g_bankDir = old;
}

extern "C" void Trial()
{
    TryImage();
    s_next = HostArena();
    HostLog("arena %08x, widget size %d, event data size %d\n", (unsigned)(int)s_next, (int)sizeof(CB3HUDTakedowns), (int)sizeof(CB3GameData));
    TryCompiler();
    for (int i = 3; i < HostNumArgs(); i++)
        TryTrack(HostArg(i));

    CTextBank *bank = (CTextBank *)Take(0x80000);
    int size = HostLoad(HostArg(2), (char *)bank);
    CTextBank **slot = (CTextBank **)Take(4);
    LoadTextBank(bank, slot);
    g_textBank = *slot;
    unsigned h = 0;
    int letters = 0;
    for (int i = 0; i < bank->count; i++)
        for (const unsigned short *s = bank->strings[i]; s && *s; s++, letters++)
            h = h * 31 + *s;
    HostLog("text bank: %d strings, %d letters, %08x, block %08x\n", bank->count, letters, h, Hash(bank, size));
    TryWidget();
}
