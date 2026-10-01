import csv, bisect
R = [
(0x011000, "core/math", "medium", "CVec4 operator* 0x11610, MMX min/max 0x114E0/0x11510, 64-byte matrix copies 0x11AF0; resource/file-load helper 0x11240 (called by 0x15F10 with Data/Global.txd, pveh/vlist.bin, Tracks/tlist.bin, Data/PrgData.bin)"),
(0x012760, "app tasks: boot/frontend loader + movie glue", "medium", "task classes vt 0x3A9154 and 0x3A9E7C (installed by ctor 0x15790); 0x14860 loads Data/stagehed.bin + Data/Frontend.txd; 0x14FB0 ovid\\movie.xwb + Sound/Front End ValueDB vars; 0x1476A registers Movie.cfg 'Gain'; 0x151D0 indexes the .xmv path table 0x383600"),
(0x015590, "game-mode classes: shared tiny virtuals", "high", "0x15590-0x15740 are 4-24 byte methods shared by the 16 big game-mode vtables (0x3A9048..0x3AA248)"),
(0x015790, "startup + game object (0x4A71A0) construction", "high", "0x15790 constructs the 0x4A71A0 game object and installs ~40 vtables; 0x15900 builds the sub-object array; 0x15A60 init (graphics 0x3C8A0, ValueDB registry at +0x83E0 -> [0x4A1E94]); 0x15F10 loads Data/vdb.xml, PrgData.bin, tlist/vlist, Global.txd, EALogin.ico then registers AI/Score/Boost/Rumble ValueDB; 0x173B0 language HeadXx/GlobalXx.bin"),
(0x0172D0, "game-state object methods (CRaceObj)", "medium", "0x172D0-0x17390 (harness-matched, this=0x4A71A0, fields +0x2E1D0..+0x2E21C); 0x17450"),
(0x018300, "save game + resource locks", "high", "CSave::ValidateSlot 0x18510, Checksum 0x185C0, VerifySignature 0x185F0 (XCalculateSignature*); CLock::TryAcquire 0x18BB0 over 16-byte records 0x3FA604"),
(0x019FE0, "app tasks: world time / per-frame processes", "low", "task classes vt 0x3A9ACC, 0x3A9E5C, 0x3A939C (installed by 0x15790); 0x1A590 'World Time %.5f'; calls into graphics manager 0x4D6170"),
(0x01B5C0, "player profiles / controller slots (support)", "low", "0x1B5C0, 0x1BE60 operate on 0x44CFC8/0x44D240/0x44D4B8 (per-profile blocks inside 0x44CB20, set up by 0x21C20 'Profile 1..3'); 0x1E5F0 this=0x73BB54"),
(0x01F7C0, "rumble / force feedback tuning", "high", "0x1F7C0 registers 47 ValueDB vars from ../Export/ValueDB/Input/rumble.cfg (Rumble/Car/*, Rumble/Collision/*, Rumble/Menu); 0x201A0 unregisters"),
(0x020860, "app tasks (misc)", "low", "vt 0x3A939C methods 0x20970-0x20C70; 0x20CD0 is the ICF-folded empty function"),
(0x0214B0, "disc error / DVD mount", "high", "0x214B0 multi-language 'There is a problem with the disc...' screen; 0x21790 'dvd:' mount (0x3F9040)"),
(0x0218A0, "profiles + lock-record classes", "medium", "0x21C20 'Profile 1/2/3' (object 0x44CB20); vt 0x3AADEC/0x3AAE18 methods 0x21D60-0x21EB0 (use lock records 0x3F9BA0)"),
(0x022040, "game-mode rule classes (16 event types)", "medium", "16 vtables of 62-68 slots (0x3A9048..0x3AA248) installed at 0x15790 into 0x4A71A0+0x2D9A0..+0x2DF44; mostly 0-caller virtuals; current-mode pointer 0x4D4788; unique methods read 'Boost Bar' / 'Score/Boost/Takedowns' ValueDB globals (0x24A40, 0x27250, 0x273F0, 0x29080, 0x29DF0)"),
(0x02C140, "track game-data (Gamedata.bgd) loader", "medium", "0x2D5B0/0x2DB60 reference Gamedata.bgd; 0x2C140 reads Score/Boost/Near Miss; 0x2DE40 EATrax (music) setup at boot"),
(0x02DF00, "rendering + effects", "high", "D3D/RenderWare-heavy: fonts 0x2EF90 (SmallFont/HeadFont/GlobalFont), vehicle glass materials 0x2F260, LOADING 0x2F650, graphics manager 0x3C8A0/0x3D690 (0x4D6170), envmapsun 0x32D80, skids fxskid 0x3B240, water Graphics/%d.bum + WaterFresnel 0x40820, blobbyshadow 0x43350, fxscrape 0x44BF0; 0x4D6730 render-state object"),
(0x04B4D0, "in-game HUD", "high", "0x4DD00 hud_sign_* / boostfire* / boostflare (table 0x388564); 0x4F020 HUD_crash_breaker; 0x52620 race clock; 0x54D90 HUD_Strikeout; 0x5A010 ' AWARDED AT '; 0x5A640 lap timer"),
(0x05C380, "event records / track data (Gamedata.bgd)", "medium", "0x5F0A0-0x5FD30 reference Gamedata.bgd and record IDs OffSgRcF/OffRRgeF/OffBrLpF/OnSgRcF; 0x5F4A0 sets current-mode pointer 0x4D4788 to mode objects 0x4D4B40/0x4D4B8C/0x4D4C28/0x4D4C9C"),
(0x060120, "frontend framework (widget/screen factories, load screens)", "medium", "0x603A0/0x60400 install frontend widget vtables 0x3AB490-0x3AB5C0; 0x62BD0/0x62EE0 Data\\LoadScrn.bin; 0x62D60/0x62DA0 texture-name tables (0x38A284/0x38A4C4: SatMap*, FE_element*, *-st1/2); 0x63B80 installs ~90 screen vtables 0x3ABDE4-0x3AC0F8"),
(0x0640B0, "frontend menu-flow handlers", "medium", "0x64230 installs ~65 one-slot handler vtables 0x3AC100-0x3AC200 whose targets are 0x64580-0x6F900 (and 0xB50C0); 0x6F900 'PS2.en'; frontend objects 0x5509AC/0x5509C8/0x557880"),
(0x06FDA0, "frontend screens (offline menus, options, debug cheats)", "medium", "screen classes from 0x63B80 (methods 0x70CB0-0x8F000); 0x71000 Movie.cfg gains; 0x769F0 debug CHEATS (R.RAGE INVINCIBLE, FORCE COMPLETION); 0x776D0 language data files; 0x7ADF0 award lock/unlock debug; 0x7B320 DNAS/BP debug text"),
(0x08F580, "frontend screens (online / EA account / Xbox Live UI)", "medium", "0x90BC0/0xA6E50 http://msgconn.beta.ea.com TOSAC; 0x962C0 xblburnout05.ea.com; 0x97EE0 TYPE/language; 0x991F0 password; 0xA5800 https TOS; online object 0x57BCFC; screen classes from 0x63B80"),
(0x0B4590, "online stats record keys", "medium", "0xB4B10 builds stat keys CRASHEXTRA, RACEEXTRA, RLAPTIME, ONLINECRASHES, FAVVEH, POINTS, BURNOUT3 ..."),
(0x0B50C0, "frontend widgets / presentation", "medium", "widget vtables 0x3AB478-0x3AB5C0 (methods 0xB5A40-0xF1DB0); CarArrow 0xBCF50/0xBD180/0xBEC10/0xCB040/0xDC3E0/0xECB60; Camchange* 0xBFCB0; car stats via VehiclePhysics ValueDB 0xC0080; TButton/Buttons 0xCE2B0; COMPCAR1 0xEB5E0/0xED280; loading_bars 0xEDDC0; volumebar 0xEF600; object 0x557A20 (138 users)"),
(0x0F2220, "frontend 3D / render helpers", "low", "D3D-only functions 0xF2220-0xF9850; 0xF31E0 (10 KB) draws via RW + D3D; called from frontend and HUD"),
(0x0FA4E0, "online game session / networking", "medium", "0xFBDD0-0x102470 '%d.%d.%d.%d' / '0.0.0.0'; 0xFC3D0 installs vtables 0x3AC6E8, 0x3AC6F8 (53 slots, targets up to 0x1BC9F0), 0x3AC7CC; objects 0x57BCFC/0x572980/0x5A3690"),
(0x1049A0, "world entities: player/race cars + crash physics", "medium", "entity vtables 0x3B1108/0x3B1120/0x3B1138/0x3B1160/0x3B1240 (installed by 0x1A99F0); 0x10C5F0 registers 'Air Ram *' / 'CAD Properties' (crash/collision tuning); 0x115130 collision-surface table eCS_* (0x3EBE9C); 0x117870 player car reads Rumble/Car/Boost, Kerb, BoostStart"),
(0x11C490, "traffic vehicles", "medium", "0x11D460-0x1203A0 HEVY/HEVYCARn class IDs; 0x11FC60 reads Rumble/Collision/Crash; vtables 0x3B11EC/0x3B1188 (0x120F30-0x125BF0)"),
(0x125A50, "physics / collision world", "low", "object 0x40F270 (also used by 0x181900-0x186030 collision code); float-heavy integrators 0x128D40-0x12EBA0; 0x1314D0 this=0x478A48"),
(0x132D10, "vehicle physics tuning (ValueDB)", "high", "0x132D10 registers 64 vars from ../Export/ValueDB/VehiclePhysics/%s.cfg (per vehicle ID, e.g. HEVYCAR1); 0x133EC0 unregisters; 0x134AC0 suspension subset"),
(0x134F80, "audio (sound manager, SFX, music)", "high", "sound manager 0x40B310 (0x135040 Voice.cfg, 0x135240 sound\\generic.awd); engine/turbo/boost 0x136210-0x137600; surfaces 0x137F50; skids 0x13B480; HUD 0x13FE10; banks 0x13F9C0 (single/roadrage/crash/elim.awd); traffic 0x1434E0; L-train 0x146A70; ESM 0x148C10; DSP B3XboxFx.bin 0x14A4E0; crash payload 0x14A710/0x14B600; crash%d.rws 0x150E80; EATrax music 0x152E00-0x1554A0; idents 0x1543B0"),
(0x156400, "asset lists: vehicles + tracks", "high", "0x157210 'pveh/'; 0x157300 vehicle classes TSPC/TRAF/HEVY/HSPC/SUPR/SPRT/CUPE/MSCL/COMP; 0x1574F0 'tracks/'"),
(0x158120, "players + camera behaviours", "medium", "0x15BFF0 'Player 1/2'; camera behaviour classes vt 0x3A93BC/0x3AA118/0x3A9514/0x3AA0C4/0x3A9C28/0x3A94FC (installed by 0x15900, this 0x414AE0)"),
(0x15F5E0, "camera tuning + replay keyframes", "high", "vt 0x3A9AB8 (0x15F5E0/0x160080) uses Intro/Linear/Catmull tables; 0x160790/0x160840/0x160B90 register ../Export/ValueDB/Camera/Camera.cfg (vector + float vars); 0x161DE0 Data\\Intro.kfs / Replay.kfs / After.kfs"),
(0x162D70, "race management (game-object methods)", "low", "0x162D70-0x167EC0 mostly this=0x4A71A0 / 0x739C60"),
(0x168170, "AI drivers", "medium", "AI state vtables 0x3A9398/0x3AA0D8/0x3AA0DC (0x168170-0x168FC0); 0x16AFD0 registers 73 vars from ../Export/ValueDB/AI/defaults.cfg into AI object 0x47A140; driver classes vt 0x3B1204/0x3B11A0 (0x1706A0-0x171650); 0x16C000-0x17A000 internal call cluster"),
(0x17A0F0, "boost bar", "high", "0x17A0F0 registers 'Boost Bar' vars from ../Export/ValueDB/Score.cfg; readers 0x17A320-0x17A5B0"),
(0x17AAC0, "in-game visual effects", "medium", "0x17CBB0/0x17D1F0 render; 0x17EE00 coronaboost/coronaglow"),
(0x180520, "collision response / crash detection", "medium", "0x183EF0 Rumble/Collision/CarVCar, 0x184590 CarVTraffic, 0x185360 CarVWorld readers; physics world 0x40F270; contact objects 0x60DFC0/0x60DFD0/0x60E200"),
(0x188750, "world environment + pickups", "medium", "0x1888F0 sunblob + enviro.dat; 0x18A170; 0x18B250 ramp / pickup_score01 / pickup_boost / check / finish"),
(0x18BF70, "vehicle models + entity classes", "medium", "vt 0x3B11C8/0x3B11A0 methods 0x18C2C0-0x18E6B0; 0x18D0E0 loads .bgv (pveh vehicle graphics)"),
(0x190220, "scoring: burnout points + boost earning", "high", "0x190430 registers 82 vars from ../Export/ValueDB/Score.cfg; 0x192320 unregisters; per-event handlers read them: takedowns, near miss 0x194EE0/0x195DD0, crash escape 0x195490/0x1965F0, tailgating 0x1959A0, air 0x196940, oncoming 0x196BE0, drift 0x196E10, grinding 0x197260, props 0x1935F0, distance 0x19A050"),
(0x19AAC0, "track bloom / static world", "medium", "0x19AE10 registers 'Bloom Parameters' from ../export/ValueDB/TrackBloom/<track>.cfg and loads static.dat"),
(0x19C740, "world streaming + traffic models", "medium", "0x19D870 streamed.dat; sector objects 0x739B60/0x64B310/0x649B28; 0x1A4260 loads .btv (traffic vehicle graphics)"),
(0x1A4710, "traffic / world population", "low", "objects 0x6137E0/0x649B28/0x5A9A00; 0x1A4710 (3.7 KB)"),
(0x1A98C0, "entity factory + ghost car", "medium", "0x1A9930/0x1A99F0 install entity vtables 0x3B1108-0x3B1240; 0x1A9C50 init; 0x1AA100 'Ghost car'"),
(0x1AABD0, "debug / tweak overlays", "low", "object 0x549E50 (0x1ACE00-0x1ADD60); 0x1AE340/0x1AE6F0 render with graphics manager"),
(0x1AE200, "ValueDB tuning registry + CgsID helpers", "high", "0x1AECC0 64-bit base-40 ID -> 12-char string; 0x1AEDB0 Register; 0x1AEE20 RegisterFloat; 0x1AEEB0 key builder; 0x1AEF80 Unregister; registry vtable 0x3A9FA4 (0x1AEFD0/0x1AF040/0x1AF180); 0x1AF0F0 re-apply; 0x1AF200 load Data/vdb.xml; 0x1AF250 CRC32"),
(0x1AF280, "math library 2 (SSE geometry)", "low", "0x1AF280 SSE matrix/vector code; callers in render, replay, physics"),
(0x1B2230, "string / unicode utilities", "medium", "0x1B2C60 UTF-8 decode (99 callers), 0x1B2EF0 int->wide string (65 callers)"),
(0x1B3190, "file system + async I/O + saves", "high", "file-device class vt 0x3AAD58 (22 slots); 0x1B33A0 open-by-device; 0x1B3990/0x1B39F0 CreateFile/ReadFileScatter; 0x1B3D60 I/O thread; 0x1B3B40 soundtrack files; 0x1B4520 XFindFirstSaveGame; 0x1B47F0 XCreateSaveGame; 0x1B4B60 write"),
(0x1B50C0, "input (XInput pads, rumble)", "high", "0x1B57E0 XInputOpen/GetState/XGetDeviceChanges; 0x1B50C0/0x1B5120/0x1B5650 XInputSetState; pad class vt 0x3A9B04"),
(0x1B5880, "timer", "high", "0x1B5880/0x1B58E0 QueryPerformanceFrequency/Counter"),
(0x1B5E70, "online: Xbox Live + EA lobby client", "high", "0x1B5EE0 GAMERTAG/USRPTR; 0x1B6640 SERVICEID/NETCFG; 0x1B90F0 BUDDY_URL; 0x1BAAF0 SYSFLAGS/ROOM; 0x1BD630 complaint types; 0x1BDBD0 /XBL/BURNOUT-CONSOLE-2005; online text table 0x36EEE8"),
(0x1BF760, "2D / UI rendering library", "medium", "sprite/text/2D draw (D3D direct), objects 0x49FAD0/0x49FA98/0x4A1AE0, small vtables 0x3A7ADC-0x3A7B88; called from frontend widgets and HUD"),
(0x1C8A60, "movie playback (XMV) + misc", "high", "0x1C92C0 XMVDecoder_CreateDecoderForFile, 0x1C93D0 GetNextFrame, 0x1C9480 CloseDecoder"),
(0x1C9600, "audio engine core", "medium", "called by sound objects 0x40B844/0x40B7F4 (0x1CD800-0x1CD9F0); calls RenderWare-side audio code at 0x1F5000-0x1FC000 and 0x20A000-0x20D000 (probably RenderWare Audio, .awd/.rws)"),
(0x1CE1F0, "streamed audio (DirectSound streams, WMA music)", "high", "DirectSoundCreateStream 0x1CE3B0, SetFormat/SetHeadroom 0x1CE6A0, Pause 0x1CE980, WmaCreateInMemoryDecoderEx 0x1CECE0, SetMixBins 0x1CEF70"),
]
funcs = sorted(int(r['va'], 16) for r in csv.DictReader(open('build/map/functions.csv')) if 0x11000 <= int(r['va'], 16) < 0x1CF05E)
starts = [r[0] for r in R]
assert starts == sorted(starts), 'unsorted'
for s in starts:
    if s not in funcs and s != 0x11000:
        i = bisect.bisect_left(funcs, s)
        print('not a func start', hex(s), 'nearest', hex(funcs[i - 1]), hex(funcs[i]))
with open('build/map/subsystem_ranges.csv', 'w', newline='') as f:
    w = csv.writer(f)
    w.writerow(['start_va', 'end_va', 'subsystem', 'confidence', 'evidence'])
    for i, (s, n, c, e) in enumerate(R):
        end = R[i + 1][0] if i + 1 < len(R) else 0x1CF05E
        nf = sum(1 for v in funcs if s <= v < end)
        w.writerow([f'0x{s:06X}', f'0x{end:06X}', n, c, e])
        print(f'{s:#08x}-{end:#08x} {nf:4} {c:6} {n}')
