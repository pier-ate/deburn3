// Disc error screen and its game state (provisional; config/tu_split.csv tu 28,
// 0x214B0-0x21920 . 0x218A0 is not part of the screen itself: it resets the input object when
// the state is entered.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "game/input.h"

// XInitDevices (0x00363D8A, XAPI) comes from <xtl.h> (via game/input.h -> cg1/xinputpad.h).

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

// ---- the start-up step that brings up input, the file devices and sound (0x21790) ----------------------------
#include "game/raceobj.h"
#include "cg1/filedevice.h"
#include "audio/soundmgr.h"

extern CDvdDevice g_dvdDevice;                  // 0x003F9040
extern CDvdFile   g_dvdFiles[5];                // 0x003F9070
extern CHddDevice g_rwDevice;                   // 0x003F9750 the "rw:" device (RenderWare's file system)
extern CHddFile   g_rwFiles[5];                 // 0x003F9768
extern char      *g_411DC0;                     // 0x00411DC0 (its +0x88 word goes to the voice wrapper)
extern int        g_57BB38;                     // 0x0057BB38
int  FileUpdate(IFile *fp, int wait);           // 0x001B3600
int  FileCancel(IFile *fp);                     // 0x001B3610
int  InstallRwFileSystem();                     // 0x001B3190
void ShowDiscErrorCallback(int error, void *user);  // 0x000214B0 (ShowDiscError as the device error callback)
extern "C" {
void RwFileFunc_1F56A0(int (*update)(IFile *, int));    // 0x001F56A0 (RenderWare: stores the update callback)
void RwFileFunc_1F56B0(int (*cancel)(IFile *));         // 0x001F56B0 (RenderWare: stores the cancel callback)
void XVoiceFunc_2423E0(int a, int b, int c);             // 0x002423E0 (voice wrapper: stores three words)
}

// FUNCTION: 0x00021790 (NONMATCHING: only &g_dvdDevice differs: ours keeps it in ESI for the +0x7BFC and g_defaultDevice stores, the game uses immediates; tried: store moved after each statement, chained store, CFileDevice-typed and volatile stores, a dvd pointer local, no callback stores, a real /GL g_dvdDevice definition)
// Start-up step (race=EBX), by the boot state at +0x2E1F8: 1 or 0x18 resets the input object first; then
// (1, 2 or 0x18) the DVD device "dvd:" with ShowDiscError as its error callback, RenderWare's file system,
// the "rw:" device, the file callbacks RW uses, and the sound manager; the state becomes 3. Always true.
bool WaitDiscReady(CRaceObj *race)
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
        g_dvdDevice.m_errorCallback = (FileErrorCallback)ShowDiscErrorCallback;
        g_dvdDevice.m_errorUser = 0;
        g_defaultDevice = &g_dvdDevice;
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
