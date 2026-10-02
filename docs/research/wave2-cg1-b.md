# Wave 2: engine services, part 2 (cg1-b)

Agent W2B_cg1_part2. TUs from `config/waves/wave2.json` → `W2B_cg1_part2`. Flags
`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.

## Status

`python tools/progress.py cg1`: **89 matched / 115 attempted** over all of cg1 (wave 1 had 13/24;
nothing that matched before regressed). This agent's files: **46 / 53**.

| TU | Result | Notes |
|---|---|---|
| `src/cg1/fs/savedevice.cpp` | **10/12** | `CSaveDevice` (0x4D13C0): XAPI save games + overlapped I/O. Reset: loop pointer bias; WaitIO: `wait` on stack vs Poll's ECX |
| `src/cg1/fs/fs_001.cpp` | **6/8** | Hard-disk file device `CHddFile`/`CHddDevice` (vtables 0x3AAD84/0x3AADA4). Open: one `lea` operand order; Seek: hi/origin register swap |
| `src/cg1/render2d/movieplayer.cpp` | 0/2 | Not movie code: `CViewCamera` (0x4D6200) update + texture-projection matrix. Both NONMATCHING (SSE scheduling; ToMatrix inlined in the harness) |
| `src/cg1/online/online_007.cpp` | **12/12** | `CBuddyClient` (0x57C1CC), EA buddy API wrapper and its callbacks |
| `src/cg1/render2d/render2d_007.cpp` | **1/1** | `Set2DState8F(bool)`: RW Xbox render state 0x8F with 2D batch flush |
| `src/cg1/render2d/refcounted_3a9aec.cpp` | **5/6** | `CChildGroup` (vtable 0x3A9AEC). Activate: only the two arg set-ups before `GetQuat` swap (same as app_001 0x13E50) |
| `src/cg1/valuedb/valuedb.cpp` | **12/12** | The whole ValueDB registry (Register, RegisterFloat, MakeKey, Crc, Find, Apply, ReapplyAll, IsFileEnabled, Load) |
| `src/cg1/audio/audiostream.cpp` | not started | 26 funcs, DirectSound streams; analysed only (see below) |
| `src/cg1/online/online_001.cpp` | not started | 44 funcs |
| `src/cg1/online/C_vt_003AC6F8.cpp` | not started | 97 funcs; the lobby client. W2A's `include/cg1/lobbyclient.h` already declares the class: whoever takes this needs that header (owned by another agent this wave) |
| `src/cg1/online/online_002.cpp` | not started | 4 funcs; analysed (below) |
| `src/cg1/movie/moviectl.cpp` | not started | 3 funcs; use W2A's `include/cg1/xmvmovie.h` (needs Open/CreateFrame/Update members added) |
| `src/cg1/online/online_010.cpp`, `render2d/render2d_001.cpp`, `audio/audioengine.cpp` | not started | session ran out |

Order deviation: after the first four TUs I did the small ones (render2d_007, refcounted, valuedb)
before audiostream, to get matches per effort.

## New matching rules

1. **Library stand-ins must let pointer arguments escape.** XAPI/CRT/EA stubs that visibly don't
   keep a pointer let LTCG prove the caller's buffer dead and **pack stack locals** (two 0x104
   buffers shared one slot; frames came out 0x104 smaller), and even overlap a buffer that the stub
   only reads with one it writes. Every stub now does `g_escape = ptr` (a `const void *volatile`
   global) for each pointer argument, and writes its out-buffers. This fixed FindSave, Read, Write
   at once (savedevice 4 → 8). Evidence: `harness/cg1/fs/savedevice.drv.cpp`. **Applies to every
   harness with stubs for non-LTCG libraries.**
2. **Declaration-order stores, again.** `CValueRegistry::Register` (0x1AEDB0) matched only with the
   entry fields assigned in declaration order (name, group, cfg, hash, flags) although the binary
   stores flags before cfg. Same as wave-1 rule 8.
3. **Parameter declaration order picks the callee-saved home.** Register's cfg arrives in EBX only
   when declared after name/group: `Register(name, group, cfg, flags)`. With cfg first the build
   had the same convention *shape* (`regs[ebx edi]`, 3 stack) but with group in EBX: compare call
   sites, not just convprobe's summary.
4. **`(lo + hi) / 2` vs `(hi + lo) / 2` and `lo`/`hi` declaration order** decide the `lea` operand
   order in binary searches (0x1AEFE0, 0x1AF180): declare `lo` first.
5. **`return x ? true : false;`** gave `setne al` directly where `return x != 0;` went through CL
   (0x1AF180).
6. **`strcpy(p + strlen(p), s)` is not `strcat(p, s)`.** The intrinsic strcat emits `rep movsd`;
   the game's byte-copy loop after a `strlen` scan is the explicit form (0x1B47F0). The choice also
   changed register allocation for the whole function (it matched only with it).
7. **A loop variable used after the loop stops VC from unrolling** a constant-count loop; a `(unsigned)i >> 1`
   gives `shr`. 0x1B4310 still differs in the strength-reduced pointer's bias (+4).
8. **`if (s == e) return; ...` vs `if (s != e) { ... }`**, plus assigning the shared tail once after
   an if/else (not in both arms), reproduced 0x1C8690; the `bool` parameter needed `CONV_STACK`
   (byte-only use, but LTCG gave it BL).
9. **vfptr padding.** A class that introduces its vptr and has `__int64` members pads the vptr to 8.
   The game's file classes have `m_owner` at +8, so the vptr comes from a data-less interface base
   (`IFile`) — or `#pragma pack`. Evidence: 0x1B3ED0 etc. only matched after splitting `IFile`/`CFile`.
10. **`imul` vs `lea` for `*0x38`** came from the element size: an extra trailing member made the
    struct 0x40 (`shl 6`); with the right size VC uses `imul` as the game does (0x1B3EC0).
11. **`switch` case blocks are laid out by the compiler**, not source order (0x1B4CF0 matched with
    any case order); an inline `default:` error return (not a `goto`) set the block layout.
12. `CONV_STACK` in a callee can change its *caller's* allocation (WaitIO/Poll, 0x1B4F00): the
    game's Poll keeps `wait` in ECX before `push ecx`; with WaitIO pinned, our Poll moves it to EDX.
    Unresolved; left WaitIO NONMATCHING to keep Poll matching.

## Names (proposed `config/symbols.csv` rows)

```
0x001B4310,CSaveDevice::Reset,func,"this=esi",guess,src/cg1/fs/savedevice.cpp,"9 units: 8 MU slots + hard disk 'u'"
0x001B43C0,CSaveDevice::TranslateError,func,"this=esi",matched,src/cg1/fs/savedevice.cpp,"GetLastError -> ESaveError"
0x001B44F0,CSaveDevice::SelectUnit,func,"this=ecx index=eax",matched,src/cg1/fs/savedevice.cpp,
0x001B4520,CSaveDevice::CountSaves,func,"this=ecx root=eax",matched,src/cg1/fs/savedevice.cpp,
0x001B45E0,CSaveDevice::FindSave,func,"this=stack name=stack ret 8",matched,src/cg1/fs/savedevice.cpp,
0x001B47F0,CSaveDevice::CreateSave,func,"this,name,mode on stack ret 0xc",matched,src/cg1/fs/savedevice.cpp,"XCreateSaveGame + CreateFile overlapped"
0x001B49C0,CSaveDevice::Close,func,"this=eax",matched,src/cg1/fs/savedevice.cpp,
0x001B4A30,CSaveDevice::Read,func,"this=eax offset=ecx ret 8",matched,src/cg1/fs/savedevice.cpp,
0x001B4B60,CSaveDevice::Write,func,"this=ecx size=eax offset=ebx ret 4",matched,src/cg1/fs/savedevice.cpp,
0x001B4CF0,CSaveDevice::Poll,func,"this=ecx mode=eax ret 4",matched,src/cg1/fs/savedevice.cpp,"state machine; 20 callers"
0x001B4F00,CSaveDevice::WaitIO,func,"this=esi ret 4",guess,src/cg1/fs/savedevice.cpp,GetOverlappedResult
0x001B4FC0,CSaveDevice::QueryFreeSpace,func,"this=eax",matched,src/cg1/fs/savedevice.cpp,
0x004D13C0,g_saveDevice,data,,likely,disasm,"game object 0x4A71A0 + 0x2A220"
0x001B3EC0,CHddDevice::GetFile,func,thiscall,matched,src/cg1/fs/fs_001.cpp,"vtable 0x3AADA4 slot 2"
0x001B3ED0,CHddFile::Poll,func,thiscall,matched,src/cg1/fs/fs_001.cpp,"vtable 0x3AAD84 slot 7"
0x001B3EF0,CHddFile::Open,func,"thiscall ret 0xc",guess,src/cg1/fs/fs_001.cpp,"d:\ read-only / t:\ create"
0x001B4000,CHddFile::Close,func,thiscall,matched,src/cg1/fs/fs_001.cpp,
0x001B4020,CHddFile::Read,func,"thiscall ret 8",matched,src/cg1/fs/fs_001.cpp,
0x001B4080,CHddFile::Write,func,"thiscall ret 8",matched,src/cg1/fs/fs_001.cpp,
0x001B40E0,CHddFile::Seek,func,"thiscall ret 0xc",guess,src/cg1/fs/fs_001.cpp,"returns __int64"
0x001B4160,CHddFile::Update,func,"thiscall ret 4",matched,src/cg1/fs/fs_001.cpp,"returns m_state"
0x001B32A0,MakePath,func,"dst=eax root=ecx 3 stack",likely,disasm,"filedevice.cpp; '/' and '\\' -> sep"
0x001B33A0,CFileDevice::OpenFile,func,"this=esi ret 8",likely,disasm,"filedevice.cpp"
0x001B3D60,CDvdDevice::Init,func,"this=eax",likely,disasm,"filedevice.cpp; I/O thread 0x1B3CA0"
0x001C8870,TexProjection,func,"cam=ecx invWindow=edx ret+offset on stack",guess,src/cg1/render2d/movieplayer.cpp,
0x001C8A60,CViewCamera::Update,func,"this=edi",guess,src/cg1/render2d/movieplayer.cpp,"0x4D6200 = g_graphicsManager+0x90"
0x001E0640,RwMatrixUpdate,func,cdecl,likely,disasm,
0x001DD220,RwFrameUpdateObjects,func,cdecl,likely,disasm,
0x001D9450,RwCameraSetViewWindow,func,cdecl,likely,disasm,
0x001BD9D0,CBuddyClient::Reset,func,"this=eax",matched,src/cg1/online/online_007.cpp,
0x001BDA40,CBuddyClient::SetLogin,func,"this=ecx user=eax ret 8",matched,src/cg1/online/online_007.cpp,
0x001BDA80,CBuddyClient::Create,func,"this=esi ret 0x10",matched,src/cg1/online/online_007.cpp,"BuddyApiCreate(Burnout3,1.0)"
0x001BDB70,CBuddyClient::Destroy,func,"this=esi",matched,src/cg1/online/online_007.cpp,
0x001BDBD0,CBuddyClient::Connect,func,"this=esi ret 8",matched,src/cg1/online/online_007.cpp,"/XBL/BURNOUT-CONSOLE-2005"
0x001BDC90,CBuddyClient::GetBuddyName,func,"this=ecx name=eax ret 4",matched,src/cg1/online/online_007.cpp,
0x001BDCD0,CBuddyClient::GetBuddyState,func,"this=ecx id=eax out=esi",matched,src/cg1/online/online_007.cpp,
0x001BDD50,CBuddyClient::GetBuddyFlag,func,"this=ecx id=eax out=esi",matched,src/cg1/online/online_007.cpp,
0x001BDD90,BuddyMsgCallback,func,cdecl,matched,src/cg1/online/online_007.cpp,"'admn' messages"
0x001BDDB0,BuddyAdminMessage,func,"msg=esi",matched,src/cg1/online/online_007.cpp,
0x001BDE00,BuddyStateCallback,func,cdecl,matched,src/cg1/online/online_007.cpp,
0x001BDEF0,BuddyKickCallback,func,cdecl,matched,src/cg1/online/online_007.cpp,
0x001BE3A0,BuddyTranslateError,func,"code=eax",likely,disasm,"online_008"
0x0057C1CC,g_buddyClient,data,,likely,disasm,"net session; right after the lobby client 0x57BCFC"
0x001C8690,Set2DState8F,func,"bool on stack, cdecl",matched,src/cg1/render2d/render2d_007.cpp,"RW Xbox render state 0x8F"
0x004A1B98,s_2dState8F,data,,likely,src/cg1/render2d/render2d_007.cpp,
0x001C8720,CChildGroup::Init,func,thiscall,matched,src/cg1/render2d/refcounted_3a9aec.cpp,"vtable 0x3A9AEC"
0x001C8730,CChildGroup::Deactivate,func,thiscall,matched,src/cg1/render2d/refcounted_3a9aec.cpp,
0x001C8740,CChildGroup::Notify,func,"thiscall ret 4",matched,src/cg1/render2d/refcounted_3a9aec.cpp,
0x001C8770,CChildGroup::Activate,func,thiscall,guess,src/cg1/render2d/refcounted_3a9aec.cpp,
0x001C8810,CChildGroup::Stop,func,thiscall,matched,src/cg1/render2d/refcounted_3a9aec.cpp,
0x001C8850,CChildGroup::SetChildren,func,"thiscall ret 8",matched,src/cg1/render2d/refcounted_3a9aec.cpp,
0x001AED70,CValueRegistry::FindFreeSlot,func,"this=ecx",matched,src/cg1/valuedb/valuedb.cpp,
0x001AEDB0,CValueRegistry::Register,func,"this=edi cfg=ebx ret 0xc",matched,src/cg1/valuedb/valuedb.cpp,"sprintf GtCommVa%04d (unused)"
0x001AEE20,CValueRegistry::RegisterFloat,func,"flags=eax group=ecx name=edx this+5 on stack ret 0x18",matched,src/cg1/valuedb/valuedb.cpp,
0x001AEEB0,ValueDBMakeKey,func,"name=eax",matched,src/cg1/valuedb/valuedb.cpp,
0x001AEF80,CValueRegistry::Find,func,"this=edi ret 4",matched,src/cg1/valuedb/valuedb.cpp,
0x001AEFD0,CValueRegistry::Remove,func,"thiscall ret 4",matched,src/cg1/valuedb/valuedb.cpp,
0x001AEFE0,CValueRegistry::FindValue,func,"this=eax ret 4",matched,src/cg1/valuedb/valuedb.cpp,
0x001AF040,CValueRegistry::Apply,func,"thiscall ret 4",matched,src/cg1/valuedb/valuedb.cpp,
0x001AF0F0,CValueRegistry::ReapplyAll,func,"this=esi",matched,src/cg1/valuedb/valuedb.cpp,
0x001AF180,CValueRegistry::IsFileEnabled,func,"thiscall ret 4",matched,src/cg1/valuedb/valuedb.cpp,
0x001AF200,CValueDB::Load,func,"this=ebx device=ecx path=eax",matched,src/cg1/valuedb/valuedb.cpp,
0x001AF250,ValueDBCrc,func,"buf=ecx len=edx",matched,src/cg1/valuedb/valuedb.cpp,
```

## TU split corrections

- **savedevice (tu 527) starts at 0x1B4310** (the CSV start is still 0x1B43C0; wave 1 said so too).
  tu 526 (statemachine) must end at 0x1B4310.
- **fs_001 (tu 525) starts at 0x1B3EC0.** 0x1B3E00 (GetFile over 0x160-byte files, vtable
  0x3AAD78 slot 2) and 0x1B3E20 (DVD async open, SetEvent on the I/O thread, this=EDI) are DVD
  device methods and belong to **filedevice.cpp**. fs_001 ends at 0x1B4170 (includes 0x1B4160).
- **online_007 (tu 539) starts at 0x1BD9D0.** 0x1BD970 is a lobby-client method (this=EDI, list at
  +0x3F0, ebx=id; called from 0xFD889): it belongs to online_006 / the lobby client.
- tu 560 audiostream: 0x1CF05E listed by `fdis`/functions.csv is past the game range (XAPI); the TU
  is the 26 functions 0x1CE050–0x1CEFC0.
- tu 551 "movieplayer" is camera code (`CViewCamera`), not movie code.

## Merge items (headers I couldn't edit)

- `include/cg1/hddfile.h` declares `IFile`/`CFile`/`CFileDevice`/`MakePath`/`OpenFile` — the base
  classes of **W2A's filedevice.cpp**. Merge into that TU's header.
- `include/cg1/valuedb.h` duplicates `include/physics/valuedb.h` (same names, same layout, full
  method set, image fields). Merge into one `include/core/valuedb.h`; never include both in a TU.
- `include/cg1/viewcamera.h`: `RwV2d`, `RwMatrix`, `RwMatrixUpdate`, `RwFrameUpdateObjects`,
  `RwCameraSetViewWindow`, `RwCameraGetFrame`/`RwFrameGetMatrix` → `include/rw/rwcore.h`; `Tan()`
  (x87 `fptan`) → `include/core/maths.h`.
- `include/cg1/childgroup.h`: `QuatPosFromMatrix` → a `CQuatPos` member in `core/matrix.h`;
  `g_vecX/Y/Z/Origin` are also declared in `assets/skin.h` → move to core.
- `include/cg1/buddyclient.h`: EA buddy-API externs (placeholder names) sit next to W2A's
  `lobbyclient.h` EA externs; a shared `include/cg1/eaonline.h` would hold both.
- The buddy client lives right after the lobby client in the net session (0x57BCFC + 0x4D0).

## Leads for the untouched TUs

- **audiostream** (0x1CE050–0x1CEFC0): a stream pool at `this+0x4D8` count, records of 0x26C
  bytes (state at +0x24, flags +0x28, `IDirectSoundStream*` at +0x248, busy byte +0x268).
  0x1CE290 is the DirectSound stream packet callback over a 0x40000 ring (copy-wrap with two
  memcpy); 0x1CE3B0 creates a 44.1 kHz stereo 16-bit `DirectSoundCreateStream` with callback
  0x1CE260; 0x1CEB10/0x1CECE0 WMA decoder (`WmaCreateInMemoryDecoderEx`). Pool methods take
  this in EBX/ESI (convprobe list in this session: see `python tools/convprobe.py xbe 0x1ce050 ...`).
- **online_002**: 0x1B8960 is a clock-sync filter (4-sample ring averages, this=EAX, out=EDI, seq on
  stack); 0x1B8AB0 inits N 0x50-byte records (two 0x20 halves; the game's loop is unrolled ×4 by
  the compiler); 0x1B8CE0/0x1B8D70 walk session players (`+0x4AC` count, 0x18 stride) and call
  online_001's 0x1B7160/0x1B7240.
- **moviectl**: `CXmvMovie` is in W2A's `xmvmovie.h`; 0x1C9200 sets up an in-place D3D texture
  (XGSetTextureHeader-like 0x360A7F with ECX=height, AL=0) — D3D LTCG callee conventions are the
  known blocker from wave 1.

## Friction

- Bash heredocs through the tool eat one level of `\\` (C string `'\\'` became `'\'`); write
  variant files with the Write tool or Python `chr(92)`.
- Naming a scratch script `dis.py` broke capstone (stdlib clash, as CLAUDE.md warns).
- `harness.py --show` prints each diff *before* its header line, which makes grepping awkward; my
  `build/agent_w2b/sec.py` slices the output per function, and `build/agent_w2b/var.py` runs
  source variants of one function (`#### name` separated) and reports diff counts — worth promoting
  to `tools/`.
- Two agents defining the same classes (file device, lobby client) in parallel waves forces
  duplicate headers; assign tightly coupled TUs (filedevice + fs_001, C_vt_003AC6F8 + online_00x)
  to one agent.
