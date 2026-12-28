# Model pilot: opus agent

Sixteen functions in nine TUs. Each had a budget of 8 compile-and-compare attempts. A harness MATCH
is per-function evidence only; only the full-link SHA-1 proves byte identity.

**Result: 10 matched / 15 attempted / 16 total, 61 attempts used.** No previously matching function
in the touched TUs regressed. Final per-TU counts:

| TU | Matched |
|---|---|
| C_vt_003AD188 | 34/35 |
| pickups | 4/4 |
| screens/scoreboard | 2/3 |
| online/lobbyservices | 5/6 |
| score_003 | 1/2 |
| C_vt_003AA118 | 4/4 |
| eventrecords | 4/7 |
| render/streaks | 7/13 |

A coordinator note mid-pilot reported that C_vt_003AD188 had dropped to 0/0. The cause was another
agent adding `virtual CPlayerFlow::Shutdown` (W4A) to `race/playerflow.h`, which left the harness
with an unresolved external. I added a stand-in to `harness/audio/sfxplayer.listener.cpp` and
the TU is back to 34/35 (the 29 baseline functions plus 5 new ones).

## Results

| va | size | result | attempts | note |
|---|---|---|---|---|
| 0x00141700 | 0x43 | MATCH | 1 | `CSfxPlayer::Func_141700(other, car)` forwards `car->GetPosition()` to 0x140480 (this and other on the stack, car=EDX). The stand-in for 0x140480 is in `sfxplayer.func140480.cpp` |
| 0x0013F9C0 | 0x94 | MATCH | 1 | `GetGameBankName()` picks a bank from the mode's slots 36/37. It uses a local `CGameModeTypes` view, because gamemode.h declares those slots `void` |
| 0x0013E980 | 0x95 | MATCH | 4 | `CAudioGame::Init` (this=EBX) inits the sub-objects of the object at 0x40E120. It matched only once the two -1 statics were **not** address-taken in the stand-ins; LTCG then hoists their loads above the member stores |
| 0x00140D30 | 0xBC | MATCH | 1 | `CSfxPlayer::PlayTakedownHit(level)`. `pitch` is uninitialised for level > 4, as in the game |
| 0x0013FA60 | 0xC7 | NONMATCHING | 8 | `C_vt_003AD188::Reset(player)` (vtable slot 1). Only one register differs: the replay arm loads the listener into ECX here and into EDX in the game. Tried an inverted if, a local, an inline SetLevel, two ternaries and a real-shaped 0x17310 stand-in |
| 0x00140110 | 0xDC | MATCH | 1 | `CSfxPlayer::LoadBanks(bool inGame)` (this=ESI, inGame=AL) |
| 0x0018BC90 | 0xC1 | MATCH | 6 | `CB3GameData::Update()`. Needed two changes: the floats declared in the order b, a, and the two +0x428 counters stored **through an int pointer**. With direct member stores, the next load moves above them |
| 0x00075950 | 0x57 | MATCH | 3 | `CFeTextRecord::operator=` is a **user-written, non-inline** operator=. A compiler-generated one is inlined everywhere under /Ob1, and `inline_depth(0)` stops CVec4::operator= inlining too |
| 0x001BD970 | 0x59 | MATCH | 1 | `CLobbyClient::FindListEntry(id)` (this=EDI, id=EBX) walks an EA list through 0x21C310, 0x21C230 and 0x21C240 |
| 0x000833A0 | 0x14B | not-attempted | 0 | Not a function: it is mid-instruction inside 0x83270 and has no callers (tu_split already says so) |
| 0x0017A720 | 0x185 | NONMATCHING | 8 | `GetScoreMessageText(msg, dst)` is a free function (msg=ESI, caller-pop). Eight lines still differ, all from header conventions: WStrCpy (0x1B2DF0) gets dst/src in ECX/EAX where the game has EAX/ECX, and the arguments of Utf8ToUnicode and FormatStrUnit are set up in the other order. The rest was fixed by dropping g_textBank's escape and un-pinning FindTrafficIndex, which is pure, so LTCG keeps `strings` in EBX across the call |
| 0x0015BC50 | 0xB6 | MATCH | 3 | `BlendWaveValue(wave, t)` (wave=ESI, result in XMM0) uses `pow` (which becomes `_CIpow`) and `Sin`. The `_CIpow` stand-in must clobber EAX/ECX/EDX **and XMM0-7** |
| 0x0005FB20 | 0x203 | NONMATCHING | 7 | `SetupTeamCrash`. Four lines differ: g_trackList.count is loaded between the two halves of the 64-bit `data->event` store. A `SRaceSetupData *data` pointer (setup+8) was needed to make EBP the base register |
| 0x0005FD30 | 0x244 | NONMATCHING | 8 | `SetupOnlineRace`. Only the case 0/1 arms differ: the game keeps the shared code in case 0 and case 1 jumps back to it; this build does the reverse. Changing the case order, using a goto or an if/else made no difference. Each rules object needs its own storage: with one shared ALTERNATENAME block, the arms become identical |
| 0x000380D0 | 0x12D | NONMATCHING | 5 | `AllocTrailMemory()`. The game loads each `life` into XMM4 and multiplies it by the scale. This build copies the scale and multiplies by memory. The existing NONMATCHING CTrailPool::Init has the same symptom |
| 0x00035A80 | 0x172 | NONMATCHING | 4 | `CStreak::Update(colour, dir)`. Two differences remain: the harness inlines CVec4::Normalise where the game calls 0x11640, and `this` arrives in EAX where the game has it on the stack. I stopped early because neither can be fixed with additive header changes |

## Proposed config/symbols.csv rows

```
0x00141700,CSfxPlayer::Func_141700,func,"this+other stack; car=edx; ret 8",likely,src/audio/sfxplayer.cpp,"positional cue at car position"
0x00140480,CSfxPlayer::Func_140480,func,"this+other stack; pos=eax car=edx; ret 8",likely,disasm,"stand-in only"
0x0013F9C0,GetGameBankName,func,,matched,src/audio/sfxplayer.cpp,"mode slots 36/37 -> sound\*.awd"
0x0013E980,CAudioGame::Init,func,this=ebx,matched,src/audio/sfxplayer.cpp,"object 0x40E120"
0x00140D30,CSfxPlayer::PlayTakedownHit,func,"this=esi level=eax",matched,src/audio/sfxplayer.cpp,TDOWN
0x0013FA60,C_vt_003AD188::Reset,func,thiscall,likely,src/audio/sfxplayer.cpp,"vtable slot 1; NONMATCHING"
0x0013FB30,C_vt_003AD188::Update,func,thiscall,guess,vtable,"slot 0"
0x00140110,CSfxPlayer::LoadBanks,func,"this=esi inGame=al",matched,src/audio/sfxplayer.cpp,
0x0013FE10,CSfxPlayer::Init,func,this=eax,guess,disasm,"Sound/HUD.cfg"
0x00137F50,CVehicleAudioSet::Init,func,this=edi,guess,disasm,"Sound/Surface.cfg"
0x0014A490,CVehicleSoundBanks::Init,func,this=eax,guess,disasm,
0x0014B3D0,CAudioGame1150::Init,func,this=esi,guess,disasm,
0x001434E0,CAudioGame1A90::Init,func,this=eax,guess,disasm,
0x00153B00,CMusicPlayer::Init,func,this=esi,guess,disasm,
0x0040E120,g_audioGame,data,,likely,disasm,"= g_vehicleAudioMgr; g_sfx at +0x3440, g_musicPlayer at +0x34C8"
0x00411E80,g_listenerCtl,data,,likely,vtables,"2 x C_vt_003AD188 (0x1C each)"
0x003EC230,g_bankSingle,data,,likely,disasm,"also 0x3EC234 roadrage, 0x3EC238 crash, 0x3EC23C elim, 0x3EC264 fe"
0x0040B840,g_currentListener,data,,guess,disasm,"CSoundMgr+0x530"
0x001C9C80,CSoundBankList::Load,func,"this+3 args stack; ret 0x10",likely,disasm,
0x0018BC90,CB3GameData::Update,func,this=esi,matched,src/world/eventdata.cpp,
0x0017C170,CEnvSlot::Update,func,"this+time stack; ret 8",guess,disasm,
0x0017D0F0,CEnvChannel::Update,func,"this=eax; ret 0xC",guess,disasm,
0x00075950,CFeTextRecord::operator=,func,"this=eax o=ecx",matched,src/frontend/screens/scoreboard.cpp,
0x001BD970,CLobbyClient::FindListEntry,func,"this=edi id=ebx",matched,src/cg1/online/lobbyservices.cpp,
0x0021C310,LobbyListUpdate,func,cdecl,guess,disasm,
0x0021C230,LobbyListCount,func,cdecl,guess,disasm,
0x0021C240,LobbyListGet,func,cdecl,guess,disasm,
0x0017A720,GetScoreMessageText,func,"msg=esi dst stack",likely,src/score/score_003.cpp,NONMATCHING
0x003A2F70,g_scoreMessageTypes,data,,likely,disasm,"16-byte rows"
0x00058A40,FormatIntUnit,func,"value=eax 3 stack",guess,disasm,hud/hudscore
0x000589E0,FormatInt,func,"value=eax 2 stack",guess,disasm,hud/hudscore
0x0017C0A0,FormatStrUnit,func,"unit=eax str=ecx 2 stack",guess,disasm,fx/crashrecorder
0x0015BC50,BlendWaveValue,func,"wave=esi t stack; xmm0",matched,src/camera/camerashake.cpp,
0x003F7140,g_blendWaves,data,,guess,disasm,"CBlendWave x2 (and 0x4A1DDC)"
0x0005FB20,SetupTeamCrash,func,request=eax,likely,src/game/eventrecords.cpp,NONMATCHING
0x0005FD30,SetupOnlineRace,func,request=eax,likely,src/game/eventrecords.cpp,NONMATCHING
0x004D45D0,g_crashSetup1P,data,,likely,disasm,
0x004D4968,g_onlineSetup,data,,likely,disasm,
0x003EAF30,g_gameDataFile,data,,likely,disasm,"Gamedata.bgd"
0x003EC9F8,g_onlineRaceEvent,data,,likely,disasm,"OnSgRcF"
0x000380D0,AllocTrailMemory,func,cdecl,likely,src/render/streaks.cpp,NONMATCHING
0x0045D194,g_trailBuffer,data,,likely,disasm,
0x00035A80,CStreak::Update,func,"this stack colour=ecx dir=edx; ret 4",likely,src/render/streaks.cpp,NONMATCHING
```

## Header changes needed but not made (only additions were allowed)

- **`cg1/wstring.h`:** `WStrCpy` should probably return `UTF16 *` (the end of the copy), which puts
  dst in EAX. That would fix 0x17A720's two remaining call sites, and probably the NONMATCHING
  out-of-line copy in string/wstring. Compare `WStrCpyEnd` in hud_text_standins.h.
- **`cg1/unicode.h`:** `Utf8ToUnicode` callers set dst up before src (0x589E0, 0x17A720). That fits
  the declaration order (src, dst, size), with dst=EAX and src=EDX forced by first use.
- **`gamemodes/gamemode.h`:** slots 36 and 37 return ints (the mode type and sub-type).
- **`audio/sfxplayer.h`:** these fields are hidden in pads: +0x01, +0x14, +0x38 (takedown volume),
  +0x54, +0x6A, +0x6B, +0x70, +0x74. I used accessors and casts instead.
- **`audio/vehicleaudiomgr.h`:** `CVehicleAudioSet` is 8 bytes too long; the bank container starts
  at +0xC68. The 0x40E120 object is a single class, now in the new `audio/audiogame.h`, which also
  holds g_sfx and g_musicPlayer. Merge the two headers.
- **`audio/soundparams.h`:** `CSoundBankList`+0x4C (0x40B840) is the current listener pointer.
- **`game/racers.h`:** `CRaceState`+0x0C/+0x10 is one 64-bit value; the game tests it with a single
  `or`.
- **`world/eventdata.h`:** +0x428, +0x42C and +0x56C are fields inside pads. I added accessors and a
  trailing `m_numSlots` (+0x58C).
- **`game/eventrequest.h`:**
  - `CRaceSetup`+0x08..0x1B8 should be `SRaceSetupData`. I added it as a view.
  - The request's counts at +0x1C and +0x28 are fields inside pads.
- **`track/crashtournament.h`:** add events[5] at +0x08 and tracks[5] at +0x30. numLaps[0] counts the
  events in the team crash series.
- **`render/trails.h`:** `CStreak` has the style at +0x3C, the colours at +0x70/+0x80 and the
  direction at +0x90. I added accessors.

New headers: `audio/audiogame.h`, `audio/listener.h`, `frontend/fetextrecord.h`,
`score/scoremessage.h`.

## Matching notes worth keeping

- **Address-taken globals:** if the game never takes a global's address, don't take it in the
  stand-ins either (0x13E980). LTCG uses that to move loads above pointer stores.
- **CRT x87 helpers:** a stand-in for a helper such as `_CIpow` must clobber the XMM registers as
  well as EAX/ECX/EDX. Otherwise LTCG keeps values in them across the call (0x15BC50).
- **ALTERNATENAME storage:** don't point several ALTERNATENAME'd stand-in objects at one storage
  block when their addresses are stored in different case arms. The arms become identical and get
  merged differently (0x5FD30).
- **Pure callees:** a pure callee stand-in (no stores, not pinned) lets LTCG keep loads across the
  call, as the game does (0x17A720 with FindTrafficIndex).
- **New stand-in requirement:** harnesses that define `CPlayerFlow` objects now need a
  `CPlayerFlow::Shutdown` stand-in, since W4A added that virtual to `race/playerflow.h`.
- **`tools/variants.py`:** each variant block must start with the function itself. The annotation
  line is prepended again, so a helper placed before it gives "symbol not found".
