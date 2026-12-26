// Disc error screen and its game state (provisional; config/tu_split.csv tu 28,
// 0x214B0-0x21920 . 0x218A0 is not part of the screen itself: it resets the input object when
// the state is entered.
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
#include "core/inobject.h"
#include "game/input.h"
#include "core/rdataconst.h"

// XInitDevices (0x00363D8A, XAPI) comes from <xtl.h> (via game/input.h -> cg1/xinputpad.h).

// ---- the disc error screen (0x214B0; the DVD device's error callback, never returns) --------------------------
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "render/graphicsmgr.h"
#include "render/eatrax.h"
#include "cg1/twod.h"
#include "cg1/fenode.h"
#include "frontend/feview.h"
#include "frontend/feicons.h"
#include "audio/musicplayerdata.h"
#include "core/loadqueue.h"
#include "core/vec4.h"

// The file's own constants, in the game's order (row 29 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
// The two lines per language (p5x: constant arrays; the game keeps them in the block of file-level constants, 0x384B48-0x384D8C).
extern const char kDiscErrorEnglish1[] = "There is a problem with the disc you are using.";                  // 0x00384B48
extern const char kDiscErrorEnglish2[] = "It may be dirty or damaged.";                                      // 0x00384B78
extern const char kDiscErrorSwedish1[] = "Spelskivan du anv\xe4nder har ett fel.";                          // 0x00384B94
extern const char kDiscErrorSwedish2[] = "Den kan vara smutsig eller skadad.";                               // 0x00384BB8
extern const char kDiscErrorGerman1[]  = "Bei der benutzten CD ist ein Problem aufgetreten.";                // 0x00384BDC
extern const char kDiscErrorGerman2[]  = "M\xf6glicherweise ist sie verschmutzt oder besch\xe4" "digt.";    // 0x00384C10
extern const char kDiscErrorFrench1[]  = "Le disque utilis\xe9 pr\xe9sente une anomalie.";                  // 0x00384C44
extern const char kDiscErrorFrench2[]  = "Il est peut-\xeatre sale ou endommag\xe9.";                       // 0x00384C70
extern const char kDiscErrorItalian1[] = "Il disco in uso ha qualche problema.";                             // 0x00384C94
extern const char kDiscErrorItalian2[] = "Potrebbe essere sporco o danneggiato.";                            // 0x00384CBC
extern const char kDiscErrorSpanish1[] = "Hay un problema con el disco que est\xe1 usando.";                // 0x00384CE4
extern const char kDiscErrorSpanish2[] = "Puede estar sucio o da\xf1" "ado.";                               // 0x00384D14
extern const char kDiscErrorDutch1[]   = "Er is een probleem met de disc die jij gebruikt.";                 // 0x00384D30
extern const char kDiscErrorDutch2[]   = "De disc is mogelijk vuil of beschadigd.";                          // 0x00384D64

extern "C" int __cdecl wsprintfW(wchar_t *buffer, const wchar_t *format, ...);   // 0x001CF979 (XAPI)
void RwCameraSetup(int gm, int a, int b);       // 0x001D9420 (cdecl)


// x that centres a line of text of 30-pixel glyphs on the safe area.
static __forceinline float DiscErrorCentreX(const wchar_t *text)
{
    float half = (float)(g_graphicsManager.m_displayWidth - g_graphicsManager.m_safeAreaLeft - g_graphicsManager.m_safeAreaRight) * 0.5f;
    float width = HudFontTextWidth(g_graphicsManager.m_font, (const unsigned short *)text) * g_k3A7964;
    return half - width * 0.5f;
}

// ---- the start-up step that brings up input, the file devices and sound (0x21790) ----------------------------
#include "game/raceobj.h"
#include "cg1/filedevice.h"
#include "audio/soundmgr.h"

// FUNCTION: 0x000214b0
// Draws two lines of text (the game's language: DVD problem / dirty or damaged) over a cleared screen, forever.
// The strings are the Latin-1 text of the original's .rdata.
void ShowDiscError(int drive, int arg)
{
    CVec4 colour;
    colour.x = 0.7f;
    colour.y = 0.7f;
    colour.z = 0.7f;
    colour.w = 1.0f;
    wchar_t line1[256];
    wchar_t line2[256];

    switch (g_language) {
    case 3:     // German
        wsprintfW(line1, L"%hs", kDiscErrorGerman1);
        wsprintfW(line2, L"%hs", kDiscErrorGerman2);
        break;
    case 4:     // French
        wsprintfW(line1, L"%hs", kDiscErrorFrench1);
        wsprintfW(line2, L"%hs", kDiscErrorFrench2);
        break;
    case 5:     // Spanish
        wsprintfW(line1, L"%hs", kDiscErrorSpanish1);
        wsprintfW(line2, L"%hs", kDiscErrorSpanish2);
        break;
    case 6:     // Italian
        wsprintfW(line1, L"%hs", kDiscErrorItalian1);
        wsprintfW(line2, L"%hs", kDiscErrorItalian2);
        break;
    case 10:    // Dutch
        wsprintfW(line1, L"%hs", kDiscErrorDutch1);
        wsprintfW(line2, L"%hs", kDiscErrorDutch2);
        break;
    case 11:    // Swedish
        wsprintfW(line1, L"%hs", kDiscErrorSwedish1);
        wsprintfW(line2, L"%hs", kDiscErrorSwedish2);
        break;
    default:    // English
        wsprintfW(line1, L"%hs", kDiscErrorEnglish1);
        wsprintfW(line2, L"%hs", kDiscErrorEnglish2);
        break;
    }

    for (;;) {
        D3DDevice_Clear(0, NULL, 0xF3, 0, 1.0f, 0);
        g_graphicsManager.m_feClearedFlag = true;
        g_graphicsManager.RenderWater(0);
        HudBeginBatch();
        Set2DMode(0);
        DrawFontString(g_graphicsManager.m_font, line1, DiscErrorCentreX(line1), 200.0f, g_k3A7964, &colour.x);
        DrawFontString(g_graphicsManager.m_font, line2, DiscErrorCentreX(line2), 240.0f, g_k3A7964, &colour.x);
        if (g_2dBatchCount > 0)
            Flush2D();
        HudEndBatch();
        RwObjectRelease(*(int *)((char *)g_graphicsManager.m_currentView + 0x58));
        g_graphicsManager.m_currentView = 0;
        g_graphicsManager.m_currentView2 = 0;
        g_graphicsManager.m_feClearedFlag = false;
        RwCameraSetup(g_graphicsManager.m_rwCamera, 0, 1);
    }
}

extern CDvdDevice g_dvdDevice;                  // 0x003F9040
extern CDvdFile   g_dvdFiles[5];                // 0x003F9070
extern CHddDevice g_rwDevice;                   // 0x003F9750 the "rw:" device (RenderWare's file system)
extern CHddFile   g_rwFiles[5];                 // 0x003F9768
#define g_411DC0 IN_OBJECT(g_soundMgr, 0x6ab0, char **)  // 0x00411DC0 (its +0x88 word goes to the voice wrapper)
#define g_57BB38 IN_OBJECT(g_netSession, 0x91b8, int *)  // 0x0057BB38
int  FileUpdate(IFile *fp, int wait);           // 0x001B3600
int  FileCancel(IFile *fp);                     // 0x001B3610
int  InstallRwFileSystem();                     // 0x001B3190
extern "C" {
void RwFileFunc_1F56A0(int (*update)(IFile *, int));    // 0x001F56A0 (RenderWare: stores the update callback)
void RwFileFunc_1F56B0(int (*cancel)(IFile *));         // 0x001F56B0 (RenderWare: stores the cancel callback)
void XVoiceFunc_2423E0(int a, int b, int c);             // 0x002423E0 (voice wrapper: stores three words)
}

// t2x: a member that stores its own `this`. VC keeps the address of an object reached through an inlined member's `this` apart
// from `&g_dvdDevice`, so the two stores do not share a register (0x217D4, 0x217F7).
struct CDefaultDvdDevice : public CDvdDevice
{
    void MakeDefault() { g_defaultDevice = this; }
};

// h17c: g_411DC0 exported in the link (what a config/data_cppescape.csv row does): link score 24 -> 29, so no such row.
// FUNCTION: 0x00021790
// t2x 11 -> 0: g_defaultDevice is stored by an inline member (MakeDefault). Older notes (m8r, 16 forms: BLOCK_BORDER 11-16, equal arms 11, dead CVec2 19. Only &g_dvdDevice differs: ours keeps it in ESI for the +0x7BFC and g_defaultDevice stores, the game uses immediates; tried: store moved after each statement, chained store, CFileDevice-typed and volatile stores, a dvd pointer local, no callback stores, a real /GL g_dvdDevice definition, esc90: inline helpers for the callback pair and the g_defaultDevice store, a slot-pointer form; re-reading g_defaultDevice from +0x7BFC drops the CSE but adds a load; sv50_09: int-typed store, if-chain, Init through the +0x7BFC pointer, unrolled rw-file stores, g_defaultDevice before the callbacks, case order, a fuller Init stand-in body (all equal or worse; the XBE has no data copy of 0x3F9040, so no folded pointer global); suspect: one of the 3 constant uses is not a use of the same expression in the game (count-of-uses heuristic, RULES esc17); best score 4 rows. esc331 (score 11 after esc329's g_57BB38 re-escape): the ESI CSE of &g_dvdDevice over the two stores is still the only difference (3 operand rows + the extra mov); class: constant-address CSE, not re-tried; f7c: ours CSEs only the two stores (Init's `mov eax` stays an immediate in both builds), ESI and EDI are free at that point in the game too, so the game's two stored values are not one expression; driver object first 11; f38j: either store removed = no hoist (5 = the missing row only), both stores with no Init call still hoist (into EAX), so two equal stored addresses always share a register here; a second extern name aliased to g_dvdDevice for one store scores 0 (diagnostic only: two names for one object are forbidden, esc644); a cross-module `CDvdDevice *const` global is folded early and hoisted again (11); static_cast to the base 11, a `CDvdDevice *&` slot 13, the +0x7BFC store after Init 14, g_dvdDevice as a member of a larger object 11-13)
// Start-up step (race=EBX), by the boot state at +0x2E1F8: 1 or 0x18 resets the input object first; then
// (1, 2 or 0x18) the DVD device "dvd:" with ShowDiscError as its error callback, RenderWare's file system,
// the "rw:" device, the file callbacks RW uses, and the sound manager; the state becomes 3. Always true.
bool WaitDiscReady(CB3Game *race)
{
    char *p = (char *)race;
    int &state = *(int *)(p + 0x2E1F8);
    switch (state) {
    case 1:
    case 0x18: {
        CInput *input = &race->input;
        input->InitDevices();
        input->ResetMenus();
        state = 2;
    }
    case 2:
        *(CDvdDevice **)(p + 0x7BFC) = &g_dvdDevice;
        g_dvdDevice.Init(5, g_dvdFiles, "dvd:");
        g_dvdDevice.m_errorCallback = (FileErrorCallback)ShowDiscError;
        g_dvdDevice.m_errorUser = 0;
        static_cast<CDefaultDvdDevice &>(g_dvdDevice).MakeDefault();    // t2x
        InstallRwFileSystem();
        for (int i = 0; i < 5; i++)
            g_rwFiles[i].m_handle = INVALID_HANDLE_VALUE;
        g_rwDevice.m_files = g_rwFiles;
        g_rwDevice.Init(5, "rw:");
        RwFileFunc_1F56A0(FileUpdate);
        RwFileFunc_1F56B0(FileCancel);
        g_soundMgr.Init();
        state = 3;
        g_57BB38 = 0;
        XVoiceFunc_2423E0(*(int *)(g_411DC0 + 0x88), 0x12, 0x1A);
    }
    *(int *)(p + 0x2E1E8) = 0x17;
    return true;
}

// FUNCTION: 0x000218a0
void CInput::InitDevices()
{
    numActive = 0;
    rumbleEnabled = false;
    active[0] = 0;
    active[1] = 0;
    active[2] = 0;
    active[3] = 0;
    for (int i = 0; i < kNumPads; i++) {
        ports[i].state = 0;
        *(int *)ports[i].pad04 = 0;
    }
    XInitDevices(0, 0);
    devices[0].Reset();
    devices[1].Reset();
    devices[2].Reset();
    devices[3].Reset();
    Init();
}

// The file devices and the drive's file slots. (q33x: from core/objdata.cpp, the constant data of row 29; the next two from game/gameobj.cpp.)
CDvdDevice g_dvdDevice;                                  // 0x003F9040
CDvdFile   g_dvdFiles[5];                                // 0x003F9070
CHddDevice g_rwDevice;                                   // 0x003F9750
CHddFile   g_rwFiles[5];                                 // 0x003F9768
int g_language;                                          // 0x0045B9BC
bool g_pal50Hz;                                          // 0x0045B9C0
