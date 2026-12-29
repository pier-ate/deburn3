# Spike: community VC 7.1 (decomp.me's archive) vs the XDK 5849 compiler

Route B spike 2 of 3 (plan: [../xbox-decompdecomp.md](../xbox-decompdecomp.md), Phase 1 item 4). Date 2026-10-18.

## Verdict: IDENTICAL (compile and link)

Every toolchain binary that matters has the same SHA-256 in the community archive and in
`sdk/xdk5849/XDK/xbox/bin/vc71/`. All outputs agree: non-/GL objects are byte-identical, and in all three
configurations the /GL LTCG harness DLLs have byte-identical `.text` and the same MATCH counts. An Xbox project needs
the user's XDK only for headers and libraries, not for the compiler or linker. In decompdecomp terms, its existing
`[msvc]` pack (part `7.1`) serves Xbox.

Archive: `https://github.com/OmniBlade/decomp.me/releases/download/msvcwin9x/msvc7.0.tar.gz` (despite the name it
holds 7.1), sha256 `49eba7f9f72644f6f872a4176baeac544e8b5dfb2be1f47bb4d439b1136ffeac`, verified before extracting.
816 files, layout `Bin/ Include/ ...`.

## 1. Inventory (identical in both trees)

| file | version | size | sha256 |
|---|---|---|---|
| CL.exe | 13.10.3077 | 86016 | 2ECF86A3EDFD3DEAE498E08298E210E984537CE9E11759930561E43F40BD2515 |
| c1.dll | 13.10.3077 | 933888 | 11F452AF93F8E686B36B348763B33D32AE2766F1B0C360A447053BF44EC50FCC |
| c1xx.dll | 13.10.3077 | 2207744 | 353F3D5DCD050B876E1C044B99C4BF47958D255F395A4919F406A19921BE4DFA |
| c2.dll | 13.10.3077 | 1867776 | BCD28F39B1798B07989C30A1DF471CF87FC20E3802D130901A08F83800E6B81E |
| link.exe | 7.10.3077 | 647168 | 0D5F9712D0DA843D787BF4CE4E678ABC6B737940996706B2C86101EAC9DF3E3C |
| lib.exe | 7.10.3077 | 5120 | 3892C55821F628961EBF177537FDB002F3423166EAD89C3AA7BC2EA1419FE1EB |
| mspdb71.dll | 7.10.3077 | 241664 | 85EBD7DCBE1B9FA756F23E5F811D7DFECCDAC0DE14271F2C18AFFBF918D8CB79 |
| msobj71.dll | 7.10.3077 | 73728 | 19CE191C44E783E70C762EF13C1E918FC07745C8F64FCFC7B217E73EF667C168 |

The trees differ in only two ways:
- The community `Bin/` has no msvcr71.dll, msvcp71.dll or MSPdb60.dll; the XDK dir has them. cl.exe still ran, using
  copies found elsewhere.
- The community archive adds cvtres.exe 7.10.3052.4, ml.exe, rc.exe and others.

No compiler or linker DLL differs.

## 2. Direct compiles

Flags `/c /O2 /Ob1 /G6 /GF /Gy /arch:SSE` (+ `/D_XBOX /DNDEBUG /I include /I harness`), XDK INCLUDE. Objects were
compared after zeroing the COFF TimeDateStamp, with the same output path for both compilers (the object embeds the
/Fo path).

- A small test file (virtual class, floats, switch): non-/GL object identical.
- 9 real sources: cg1/online/lobbyclient, cg1/audio/audioengine, gamemodes/crashmode, ai/aiplanner, score/score,
  game/gameobj, world/trafficsystem, frontend/raceresults and vehicle/entitytable (41-119 KB objects). **9/9 non-/GL
  objects byte-identical.**

## 3. /GL objects and the harness

/GL objects aren't byte-comparable between compilers. They embed `-compiler:<bin dir>` in the IL directive, and even
the same compiler run twice differs in 2 header bytes (timestamps). The real check is the linked LTCG DLL.

Set-up:
- A private copy of the tree, with `B3_SRC_ROOT` pointing at it.
- `B3_INPUT_ROOT` pointing at a copy of the XDK include/lib/bin, orig/ and build/map/, so the real tools ran
  unmodified. The vc71 bin was swapped between configurations.
- Each run: `tools/harness.py ... --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --no-datacheck`.

The three configurations:
- `xdk`: XDK files.
- `clxdklink`: community cl/c1/c1xx/c2 with XDK link/lib/mspdb/msobj.
- `comm`: all community.

The binaries are hash-identical, so the three configurations are the same bytes on disk; the runs mainly confirm the
swap procedure and that harness results reproduce.

| TU | xdk MATCH/total | clxdklink | comm | DLL .text equal in all 3 | per-function results equal |
|---|---|---|---|---|---|
| cg1\online\lobbyclient | 94/96 | 94/96 | 94/96 | yes | yes |
| cg1\audio\audioengine | 67/80 | 67/80 | 67/80 | yes | yes |
| gamemodes\crashmode | 67/76 | 67/76 | 67/76 | yes | yes |
| ai\aiplanner | 56/82 | 56/82 | 56/82 | yes | yes |
| score\score | 55/73 | 55/73 | 55/73 | yes | yes |
| game\gameobj | 46/53 | 46/53 | 46/53 | yes | yes |
| world\trafficsystem | 39/66 | 39/66 | 39/66 | yes | yes |
| frontend\raceresults | 39/44 | 39/44 | 39/44 | yes | yes |
| vehicle\entitytable | 17/37 | 17/37 | 17/37 | yes | yes |

The xdk counts equal the committed build/progress.json counts for these TUs.

## Not tested

- The final full-XBE link (tools/ltcgfull.py). With hash-identical binaries the result is determined by the inputs.
  The XDK `.lib` files (d3d8ltcg.lib etc.) are still required.
- The community `Include/`/`Lib/` (VC runtime headers): not relevant, since Xbox code uses the XDK headers.
