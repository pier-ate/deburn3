# pa3: the libraries' floats and the two steps in block K

30 December 2026. Basis: the final link i88 (read only). Scratch: `build/agent_pa3/` (`rel.sh` relink, `fl.sh` private final link, `first.py` readers of a value in the order in which
our link generates them, `pcmp.py` the game's float pool against ours, `kat.py` K around an address, `exp.py` and `exp2.py` small programs). The rules are in `docs/research/final-link.md` "pa3".

## Before and after

| | i88 | after (relink pa3c) |
|---|---|---|
| floats that the game's libraries keep and ours lose, because our pool has them | 16 of 16 (64 bytes) | 0 |
| steps inside K that i88 had new (0x3A3FEC, 0x3A4610; 4 bytes each) | 2 | 0 |
| functions lost in the whole-program link | - | 0 (0x5F4A0 differs in both: the known load-order tie) |

Private final link `build/agent_pa3/f1/own` (objects of the relink pa3c, tools and other sources as committed, without pb2's changes; before the pads):

| | i88 | f1 |
|---|---|---|
| library .rdata: first unbroken stretch from 0x36B7C0 | 0x91C bytes | 0x4090 bytes, to 0x36F850 |
| library .rdata in place | 9,548 of 96,464 bytes | 16,528 of 96,532 |
| the swap 0x36C0DC / 0x36C17C (dsapi) | there | gone |
| where block K stands | 0x38 bytes too early, with two steps | 8 bytes too late, no such step |

**K does not stand in place yet: it is 8 bytes too late.** The steps left in front of it:

| from | distance | cause |
|---|---|---|
| 0x36F850, 0x370128, 0x370174, 0x370390, 0x37054C | +8, +0xC, +0x10, +0x18, +0x20 | EA's five texts: 32 bytes too many (below) |
| 0x371124, then 0x371150 | +0x1C, +0x18 | 500.0: vfntcreatefont.obj's copy is folded with `g_k3A2808` (selectany, ai/aituning.cpp) and the linker kept ours; 4 bytes, and 4 of padding |
| 0x372B18, then 0x372B28 | +0x14, +0x10 | 1.15: folded with our `kVelMost` in 0x186E70 and again ours was kept; 4 bytes, and 4 of padding |
| the end of the part | +8 | 8 bytes of padding or of the voice library's tables; the place was not looked for |

The pairs 500 and 1.15 are both complete in the program; only which of two equal COMDATs stays is wrong. finallink.py's own notes (`linkicf.py`) say that this is an accident of the linker's sort,
which changes with the number of COMDATs: in i88 the library's 500 was kept. In my small programs the library's copy was always kept. So these two may turn round by themselves with the next change.

**Still missing for K: with the library's 500 and 1.15 kept, only the texts' 32 bytes are too many** (and the padding that depends on them). No float value is missing any more.

## Value by value

| value, library address | the game reads it at | why ours did not | repair |
|---|---|---|---|
| 0.8, 0.75 (0x36C2B0, 0x36C2F8) | world/worldstream.cpp's copies of irradiance.h, 0x3A5600, 0x3A55F8 | UnpackLight 0x19C640 had 1.6, 0.6, 0.4 | products of the header's constants |
| 1.25 (0x372CC0) | hud/awardmessage.cpp 0x3895BC | 0x568A0 had 0.25, 0x56570 23.3333359 | `krPopOvershoot - 1`, `(krSquashWidthStart - 1) / krSquashFlashTime` |
| 160 (0x372AA0) | score/score.cpp 0x3A49FC | 0x197430 had 25600 | `krScoreValue160 * krScoreValue160` |
| 96 (0x372CB4) | frontend/widgets/carousel.cpp 0x395BE4 | 0xBDD90 had 144 | `krPicturesPanelX + krSlideDistance * 0.5f` |
| 0.85 (0x371120) | audio/trackaudio.cpp 0x39CC00 | CSoundMgr::SetSfxGains was first | `CrashEventVolume` in trackaudio.cpp for the step that stood there 15 times |
| 0.65 (0x36C2F0) | score/boostfx.cpp 0x3A2D54 | a helper of render/blursetup.cpp was first | the helper stands in boostfx.cpp (`BoostBlurStrength`) |
| 2.5 (0x36C2B4) | score/boostfx.cpp 0x3A2D50 | a helper of ai/aibehaviour.cpp, then CB3HUD::Update | `HeldFlame` in boostfx.cpp; the AI's helper gets 2.5 as a parameter |
| pi/2 (0x36D6B8) | 0x39A25C | AISteerAcos (0x171E30) | `kHalfPi`, as the other users have it |
| 0.0125 (0x372ACC) | physics/partdamage.cpp 0x39B6EC | the copy of the same function in playercarphysics.cpp | krHitStrengthScale by name (physics/cardamage.h) |
| 0.999999 (0x372CBC) | game/savegame.cpp 0x384028 | five copies of JoltLarge | by name (`g_k384028`, readable name krSaveAlmostOne, core/rdataconst.h) |
| 0.375 (0x3731FC) | 0x3A7F38 | PlaceVoice 0x1CA9A0 | `kThreeEighths` |
| 0.01 (0x36C2C8) | 0x3A7ED8 | TruncateTimeToHundredths 0x198F90 | `kHundredth` |
| 0.35 (0x372CD4) | 0x39B2B0 | SoundCurveSetDefaults | `kPoint35` (both copies) |
| 30 (0x372CD0) | 0x3A7964 | SBarBoxParams (hud/hudscore.cpp) | `kThirty` |
| 1.15 (0x372B18) | the library's copy itself | our pool had one of its own | `static const float` inside 0x186E70 |
| K 0x3A3FEC | - | world/vehiclefire.cpp needs a krUnitScale (vec4.h, since today) | vehiclefire.cpp is part of world/environment.cpp |
| K 0x3A4610 | - | padding of an 8-byte table behind the first step | nothing |

What is well founded and what is not: the products (0.8, 0.75, 1.25, 160, 96) follow from the numbers themselves, the odd last bit of 23.3333359 is a proof. The merge follows from the count of
header constants. By name (0.375, 0.01, 0.35, 30, 0.999999, 0.0125, pi/2) says only that this function is not the one that put the number in; which function of the owner's file did is not known.
`HeldFlame`, `CrashEventVolume` and `BoostBlurStrength` are helpers of ours, as many in these files; that the original had them is likely only for `CrashEventVolume` (15 equal places).

0.2 (0x372B20) is no gap: the 4 bytes behind it are padding that follows from the steps before.

## What does not follow from the source

- **Five texts of EA's library** (0x36F850-0x37054C: "unknown", "F", "l*", "DUPL", "CPAT", 32 bytes with their padding): our library part has them, the game's has not, because a game file
  has the text first (0x3B167C, 0x3AC3EC, 0x3B1454, 0x3B1644, 0x3B1500). The functions there were dropped and nothing of their code is known (pc2.md). Writing some would be invention. **Left out (2026-12-30): a known gap, no placeholder functions.** Reopen it only when another version of the game
  shows the real ones.
- 0x36C0DC / 0x36C17C (dsapi's 0xA0 and 0x10 bytes) was order only; in f1 it is right without a change of mine, so it depends on the link too.
- Three selectany names in ai/aituning.cpp and four others (rule 9b) are COMDATs that the game does not have. A reader that takes their address keeps them. A plain `extern const` in their place
  would add 4 bytes to K (not measured); reading the number directly is what would remove them.

## Checks

- Harness (`progress.py --no-map`) for each changed file: every function matches: worldstream 24, awardmessage 14, score 67, b3aidriver 15, aibehaviour 14, boostfx 4, blursetup 3, audioengine 65,
  vehiclesoundset 11, trafficaudio 16, trackaudio 48, audiogame 9, soundmgrpause 4, soundmgrshutdown 1, savegame 14, menuinput 29, partdamage 56, effectsmanager 53, localplayercar 15,
  playercarphysics 37, environment 21, hudscore 9, carousel 29.
- Whole-program relinks pa3a, pa3b, pa3c of i88 with all changed files (`B3_LTCGFULL_ICF=1`): no function lost.
- Full `progress.py --no-map --jobs 3`: 4249 of 4249 attempted matched, EA 433 of 433. The 5 functions missing from that total were four front-end drivers (cheatmenu, language, loading, mainmenu)
  that lacked a definition of the 0.999999; after the constant got its address name (`g_k384028`, core/rdataconst.h) they match (1, 1, 1, 2). No second full run was made after that.
- The relinks were made before that renaming and before pb2's last changes. Not run: fullbuild.py, datacheck.py, commentcheck.py, a PC build.

## For others

- world/vehiclefire.cpp is gone (tools/filemerge.py; its two drivers are `harness/world/environment.vehiclefire_*.cpp`). environment.cpp has `#ifndef HARNESS_FIRE_ONLY` round its first part,
  for the harness of fx/effectsmanager.cpp only. `config/xcu/link_order.csv` and `file_moves.csv` still name the old file, as they do for earlier merges.
- port/ names none of the moved things (searched for vehiclefire, BoostBlend); a PC build was not made.
- pb2 changed effectsmanager.cpp, environment.cpp and their drivers at the same time (.bss definitions). The relinks used i88's version of those lines (`build/agent_pa3/mkover.py`).
