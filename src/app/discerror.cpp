// The screen "there is a problem with the disc", and the start-up step that brings up the pads, the file devices and the sound.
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

// ---- the disc error screen (0x214B0) ---------------------------------------------------------------------------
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
#include "cg1/viewcamera.h"

// The file's own constants, in the game's order: the two lines of the message in each language.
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
    float width = HudFontTextWidth(g_graphicsManager.m_font, (const unsigned short *)text) * kThirty;
    return half - width * 0.5f;
}

// ---- the start-up step that brings up input, the file devices and sound (0x21790) ----------------------------
#include "game/b3game.h"
#include "cg1/filedevice.h"
#include "audio/soundmgr.h"
#include "frontend/flow.h"              // LANGUAGE_
#include "core/loadsteps.h"             // LOADSTEP_

// FUNCTION: 0x000214b0
// Draws two lines of text (the game's language: DVD problem / dirty or damaged) over a cleared screen, forever.
// The DVD device calls it on a read error (as its error callback) and CLoadQueue::Update when the device reports one; it never
// returns, the player has to switch off.
void ShowDiscError(int error, int user)
{
    CVec4 colour;
    colour.x = 0.7f;
    colour.y = 0.7f;
    colour.z = 0.7f;
    colour.w = 1.0f;
    wchar_t line1[256];
    wchar_t line2[256];

    switch (g_language) {
    case LANGUAGE_GERMAN:     // German
        wsprintfW(line1, L"%hs", kDiscErrorGerman1);
        wsprintfW(line2, L"%hs", kDiscErrorGerman2);
        break;
    case LANGUAGE_FRENCH:     // French
        wsprintfW(line1, L"%hs", kDiscErrorFrench1);
        wsprintfW(line2, L"%hs", kDiscErrorFrench2);
        break;
    case LANGUAGE_SPANISH:     // Spanish
        wsprintfW(line1, L"%hs", kDiscErrorSpanish1);
        wsprintfW(line2, L"%hs", kDiscErrorSpanish2);
        break;
    case LANGUAGE_ITALIAN:     // Italian
        wsprintfW(line1, L"%hs", kDiscErrorItalian1);
        wsprintfW(line2, L"%hs", kDiscErrorItalian2);
        break;
    case LANGUAGE_DUTCH:    // Dutch
        wsprintfW(line1, L"%hs", kDiscErrorDutch1);
        wsprintfW(line2, L"%hs", kDiscErrorDutch2);
        break;
    case LANGUAGE_SWEDISH:    // Swedish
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
        g_graphicsManager.StartView(0);
        HudBeginBatch();
        Set2DMode(0);
        DrawFontString(g_graphicsManager.m_font, line1, DiscErrorCentreX(line1), 200.0f, kThirty, &colour.x);
        DrawFontString(g_graphicsManager.m_font, line2, DiscErrorCentreX(line2), 240.0f, kThirty, &colour.x);
        if (g_2dBatchCount > 0)
            Flush2D();
        HudEndBatch();
        RwObjectRelease((int)g_graphicsManager.m_currentView->m_camera);
        g_graphicsManager.m_currentView = 0;
        g_graphicsManager.m_currentBlurView = 0;
        g_graphicsManager.m_feClearedFlag = false;
        RwCameraSetup((int)g_graphicsManager.m_fullView.camera, 0, 1);
    }
}

extern CDvdDevice g_dvdDevice;                  // 0x003F9040
extern CDvdFile   g_dvdFiles[5];                // 0x003F9070
extern CHddDevice g_rwDevice;                   // 0x003F9750 the "rw:" device (RenderWare's file system)
extern CHddFile   g_rwFiles[5];                 // 0x003F9768
// The console's sound device as RenderWare Audio keeps it: the beginning of its RwaDevice (renderware/audio/rwavoice.h).
struct SSoundDevice
{
    char  m_pad[0x88];
    void *m_effectImageDesc;                    // +0x88 the DSP effects that were loaded
};
#define g_dspEffects IN_OBJECT(g_soundMgr, 0x6ab0, SSoundDevice **)  // 0x00411DC0 (CEngineDsp::m_effects)
#define g_voipRef IN_OBJECT(g_netSession, 0x91b8, int *)  // 0x0057BB38
int  FileUpdate(IFile *fp, int wait);           // 0x001B3600
int  FileCancel(IFile *fp);                     // 0x001B3610
int  InstallRwFileSystem();                     // 0x001B3190
extern "C" {
void RwFileFunc_1F56A0(int (*update)(IFile *, int));    // 0x001F56A0 (RenderWare: stores the update callback)
void RwFileFunc_1F56B0(int (*cancel)(IFile *));         // 0x001F56B0 (RenderWare: stores the cancel callback)
void VoipSetEffects(int a, int b, int c);             // 0x002423E0 (voice wrapper: stores three words)
}

// ONLY-MATCHING: a member that stores its own `this`, so that WaitDiscReady's two stores of the device's address stay apart.
struct CDefaultDvdDevice : public CDvdDevice
{
    void MakeDefault() { g_defaultDevice = this; }
};

// FUNCTION: 0x00021790
// Start-up step; in spite of its name it waits for nothing. By the boot state at +0x2E1F8: 1 or 0x18 resets the input
// object first; then (1, 2 or 0x18) the DVD device "dvd:" with ShowDiscError as its error callback, RenderWare's file system,
// the "rw:" device, the file callbacks RW uses, and the sound manager; the state becomes 3. Always true.
bool WaitDiscReady(CB3Game *race)
{
    int &state = race->bootState;
    switch (state) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_RELEASED: {
        CInput *input = &race->input;
        input->InitDevices();
        input->ResetMenus();
        state = 2;
    }
    case 2:
        IN_OBJECT(*race, 0x7bfc, CDvdDevice **) = &g_dvdDevice;         // g_fileDevice
        g_dvdDevice.Init(5, g_dvdFiles, "dvd:");
        g_dvdDevice.m_errorCallback = (FileErrorCallback)ShowDiscError;
        g_dvdDevice.m_errorUser = 0;
        static_cast<CDefaultDvdDevice &>(g_dvdDevice).MakeDefault();    // the device for paths without a name in front
        InstallRwFileSystem();
        for (int i = 0; i < 5; i++)
            g_rwFiles[i].m_handle = INVALID_HANDLE_VALUE;
        g_rwDevice.m_files = g_rwFiles;
        g_rwDevice.Init(5, "rw:");
        RwFileFunc_1F56A0(FileUpdate);
        RwFileFunc_1F56B0(FileCancel);
        g_soundMgr.Init();
        state = 3;
        g_voipRef = 0;
        VoipSetEffects((int)g_dspEffects->m_effectImageDesc, 0x12, 0x1A);
    }
    race->loadStep = LOADSTEP_READY;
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

// The file devices and the drive's file slots.
CDvdDevice g_dvdDevice;                                  // 0x003F9040
CDvdFile   g_dvdFiles[5];                                // 0x003F9070
CHddDevice g_rwDevice;                                   // 0x003F9750
CHddFile   g_rwFiles[5];                                 // 0x003F9768
int g_language;                                          // 0x0045B9BC
bool g_pal50Hz;                                          // 0x0045B9C0
