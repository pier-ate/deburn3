# rn5: the merges tb6 prepared, and the name wishes of round 6

Every row with its evidence: `build/rn5/names1.csv` (merges), `names.csv`, `members.csv`, `members2.csv`. **Not proven:** no full link was made.

## Merged (tb6.md, "The 18 files that wait")

`CGearboxGears` -> `CGearbox`; `SSortRecord` -> `SOnlineBoardRow`; `SFilmMenu` -> `CB3MyBurnoutExtrasPage` (its `Item` is `CMenuItem`); `CBuddyList` -> `CBuddyClient`; `CHullPairBlock` -> `CCollisionPair`; `SFxHitSrc`, `SFxHitSrcB` -> `CCollidingPair`; `SPartMeshVerts`, `SPartRefitHull` -> `SPartMesh`; `RwCameraSetup` -> `RwCameraShowRaster` (PC version: `PortShowRaster`, new `port/src/app/discerror.cpp`). The comments at `CSlotContact::pad2D`, `SFxCar`, `CRacerSlot`, `CPlayerCarView`, `CFeTallyObj`, `CStaticInstance` as tb6 has them.

## Renamed

| Where | Old -> new |
|---|---|
| `CSnapshotBuffer` | f60, f70, f74 -> m_error, m_size, m_align |
| `CB3HUDScore`, `CB3HUDImpactTime` | m_bonus, m_bonusEvent -> m_beginnerEvent |
| `CStaticWorld` | data44, data48, tablesA, tablesB, numTables, data58 -> kindOfProp (propKinds was taken), propMatrices, propCounts, propLists, numSections, sections |
| `CEnvHeader` | v00, f10, f14, f1C, f20, v60, v70 -> fogColour, fogEnd, fogRange, sunKeyValue, flareAlpha, lightColour, sunColour |
| `BuddyEventT` | iA .. iE -> iType, iKind, iCode, iTime, iFlags (the types stay int) |
| `CB3SoundScrape`; `CAabb`; `CPickSlot` | time, levelA, levelB -> m_fade, m_value, m_volume; a, b -> upper, lower; spr0-2 -> panel, name, line |
| widgets | m_outlineColour -> m_shadowColour; m_oldFlagBox -> m_oldArrows; `SRow::bar` -> text; the sound page's m_leaving -> m_accepted |
| functions | `CB3AwardTextComponent::Init` 0xB95B0 -> `CB3BackgroundComponent::Init`; `CPickupMarker::Update`, `CRampMarker::Update` -> `Draw`; GetRequestStatus2 -> GetLobbyStatusAgain; DrawFeFlagBox -> DrawFeDirectionPad; PickE0740, PickE0250 -> CallBuildEventSlots, CallUpdateEventSlots; SetTexelBiasInline -> SetDepthInline; HexDigitValueInline -> Base36DigitValueInline; IdListIsEnabled -> TrackHasNoLaps; Cursor.. -> Bar.. (carstatbars.cpp) |
| classes | STourSetup -> SPartySetup; SBtVertex -> SAxisVertex |
| numbers | HINT_ names for the prompt bits from 0x80000000 on (widgetmgr.h) and their users; COLS (gamebrowser.cpp); MSGBOX_OK (flow/rankings.cpp) |
| locals, types | foundSelf -> menuPlayerHere; `BoardApply(bool fit)`; `empty` -> numFull (rwawmasource.c); the sphere of TriangleSphereTest and WalkMeshSphere is a `const CVec4 *` |

Removed, used by nothing: FlowState170_LinkDown, kMenuSound, ReadDatagram, 12 `#define`/`#undef` lines in screenclasses.h, `Push` in dspfilter.cpp.

## Left, and why

| Left | Reason |
|---|---|
| g_vsDeclFlare*, g_vsFlare*Code, g_bootAxis*, g_feFlagBoxTexture, kCursor* | the brief: names of data |
| `LobbyRequestGetId` on lists | one folded address under two names; the PC version has its own (port/online/offline.cpp) |
| `m_gameName + 0x20`, `+ 0x40` (lobbyclient.cpp) | changes code, not a name |
| g_rwXb* sizes, unsigned NumDirty (include/rw/rwcore.h) | types of data; could change code or order |
| RwSoundSetPan .. as in renderware/audio; `iArg`, `iAddr` in buddyapi | declared with other types; all callers would change |
| CEventInfo, CSeriesView (b3game.h); g_pBuddySocks and the like | tc1's; a merge that nobody has checked, and names of data |

## To watch in the full link

- No global, constant or static table was renamed. What could still differ: the merges above; the changed symbols of TriangleSphereTest, WalkMeshSphere, CB3BackgroundComponent::Init (its body has no local copy of `this` any more) and RwCameraShowRaster (now called through RenderWare's own declaration); the removed inline functions in signin.cpp and dspfilter.cpp.
- vehiclesoundset.cpp lost a cast; collisionhull.h is included earlier in entitytable.cpp.

## Checks

- **Whole tree** after the last edit: 4254 of 4254 attempted and matched, EA 433 of 433, no ERROR or DRIFT (`build/rn5/progress_final.log`). rwawmasource.c: 23 of 23.
- **datacheck:** 665 WRONG and 6 ORDER, the same rows as before.
- **PC version:** 802 of 802 files compile; linked as `deburn3_rn5.exe` (deleted again, never run) with one unresolved symbol, as before; portdatacheck 26 DIFFERS.

## Reviews

`build/coord/renamed_reviews5.json`: 33 files in which only names changed; screenmgr.h with tb2's evidence is one of them. `build/rn5/ready.py`: 64 files without a valid record are ready, none waits.

**Changed in more, for a reader (40):** carscrape.h, trackaudio.h, cg1/buddyclient.h, intersection .h/.cpp, xnetlink.h, eaonline/buddyclient.h, fefade.h, boardinput.h, gameoptions.h, screenclasses.h, rewardtext .h/.cpp, satnav.h, toursetup.h, widgetmgr.h, rwcore.h, entitycontacts.h, gearbox.h, envlight.h, staticworld.h, dspfilter.cpp, vehiclesoundset.cpp, buddypresence.cpp, afterrace.cpp, films.cpp, flow/rankings.cpp, signin.cpp, gamebrowser.cpp, gamefilter.cpp, lobbypage.cpp, raceresults.cpp, lapboard.cpp, prompts.cpp, gameobj.cpp, hudscore.cpp, partfit.cpp, rwawmasource.c, playercarphysics.cpp, rigidbody.cpp. Out of date before this job: carview.h, menuflow.h, screenviews.h, resulttally.cpp, screens/worldmap.cpp.
