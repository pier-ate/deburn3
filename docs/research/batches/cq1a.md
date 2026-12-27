# cq1a: comments of src/frontend/widgets

All 49 source files are done, none left (`menutextids.inc` is generated and was not touched). commentcheck: 0 with other code; comment lines 5692 -> about 3800.
One address left C_vt_003AB578.cpp, 0x00406A88, which was history. Nothing built. The 2 notes matchnotes.py still lists in C_vt_003AB4D0.cpp are not history ("0 -> 1" of a wave, a variable `l0f`).
Evidence below: "text N" = string of the text bank, "PS2" = name in the PS2 symbols, else the code itself. File names without `C_vt_003`.

## Mistakes and oddities
- **0xB95B0 `C_vt_003AB478::Init` belongs to CB3BackgroundComponent (AB4F0)**: its only caller (0x60575) passes g_widgetMgr+0 = m_w0000; loadscreen.cpp needs a cast for it. Members +0x20, +0x24, +0x38, m_65 to m_67 go with it.
- AB598: Release tests `g_game.current != &g_special` before it frees the bars, Open tests crashSetup2P. AB528 has no caller that fills it, AB5B8 (connection animation) none that opens it.
- AB4C8 Slot0 with sel == -1 reads before the list (0xF0372). AB5A8 clears 0x40 of a 0x80-byte buffer. AB558 Setup frees an old title in the wrong layer. All as in the game.
- Unset reads, as in the game: Func_DAED0's event arm (`pt`), Func_D4C80 (`j`, 0xD4CA7), TallyStartRow case 17. FeTallyAwardRows uses mode A's points for player 2 too (0xB6BB0). `krFollowerHalfGap` initialises itself (0).
- Annotations: `0x000d8530?Func_..` and `0x000daed0?Func_..` lack a space; about 20 symbols are cut off (0xe6f60, 0xd0860, 0xd0890, 0xd29c0, 0xeff90, 0xca090, 0xf1410, 0xb7a30, 0xe4e10, ..). Left as they were.
- Duplicates: `#define g_fe_5A3759` twice in AB500, `g_feScr_5595A4` twice in AB490. Unused helpers in AB5D0, AB4C0, AB4F0, widgets_009. Empty inline_depth pragma pair before AB5B8's Slot0.
- frontend-widgets-questions.md: AB478 reads string 0xB26, not 0xAA6.

## Names for the renaming step (old -> new; evidence)
- Files `C_vt_*` -> the PS2 `CB3*Component` names (docs/research/classes.md).
- AB4D0 (region map): m_isVehicle -> m_isCrashJunction (text 2850, PS2 IsCrashJunction); Func_D8530 Prepare; DC3E0/DD9C0 open/close event list; DE220 UpdateIntro; DF960 BuildSlots; E09F0 FreeSlots; E0440 FadeOutSlots; E0CA0/E0E80 open/leave location; E12D0 UpdateZoom; E1F10 Update; D80E0 count events.
- g_vehicleIds, AB568 m_vehicles/m_vehicleText -> crash junctions (same evidence).
- AB500 (results): SetCameraTarget 0xE7E40 -> FadeTable; E4A30 Clear; E4BD0 LayoutRows; E5390/E54F0/E59A0/E6780/E6B70/E78B0 page set-ups; E68F0 AddTotalWinsRow; E6320 AddUnlockRow; E7A70 UpdateCountingNumber; E7EA0 SlideRowsIn; E84E0 UpdateStandings; E8BC0 UpdateSummary; E8A70 HighlightItem. Its `CFeSpriteDef *` text parameters and m_140 are `const UTF16 *`.
- AB520: FeListScroll 0xEAC60 -> BuildPage; EB5E0 BuildRecordTable; EBE20 BuildTargetList; FeListUpdate 0xEC2E0 -> DrawConnectorLines; g_modeTextIds3 -> target text ids; kPlayText1 -> trophy names.
- AB538: SMenuItem::highlighted -> greyed; D1660 GetAnswer; D19F0 FillItems; D1930 MoveBar; D2020 ShowSaveSlot. AB4C8: EF170 OpenList; EFC60 UpdateArrows; SetSeparatorOn -> SetYesNoOption (texts 422/423); parameter centreX -> centreY.
- AB5A8 (on-screen keyboard, PS2): CE080/CE140/CE200/CE250 SelectNextLeft/Right/Up/Down; CFA90 AddCharToString; CED80B SetupKeys; CE2B0 SetupTable; D0120 SetAllowableCharacters; code: CDDD0 Show, CDAD0 Prepare, CF2E0 PressKey.
- AB4C0: UpdateBounds -> SwapAmounts; CA700 SetAmount. AB4E0: CFeLobby -> car list (PS2 CB3CarouselComponent); BD5E0 PrepareCarSelect (PS2); BE250 FillEntries; NextVariant/SetVariant -> colour. AB588: E3140 LayoutLabel; E3980 Release.
- AB558: CMenuItem::enabled -> greyed; highlight -> isNew (text 0xF4); SetFlags 0xF1FC0 -> StartSlide. AB5D0: D4700 Prepare; D5DA0 SetPrompts; D4C80 FitTexts. AB530: C5B20 Open; C7C20 TurnTo.
- AB490: SetArrow 0xC8BF0 -> ShowMedal; FeArrowDraw -> DrawMedal; FeTitleApplyStyle -> SetWinnerCaption (texts 752, 2569); C8A60 ShowWinner. AB4A8: ED140 Release; ED6C0 FitToText. AB488: Rebuild -> ShowIcon; GetCount -> GetBonusTexture. AB5A0: CCC90 Release; CD190 SetText.
- AB4E8 (carstats): C0230 UpdateLoadState (PS2); BFCB0 Open; C07E0 UpdateTurntable; C0960 UpdateUnlockCamera; C1350 UpdateNoise. AB4F0: FadeTo -> PrepareBorders (PS2). AB578: Cursor* -> stat bars. AB518 (credits): C3370 Open(skipPreface); C36F0 UpdateScroll; C3D00 AddNextLine; g_c518Table -> credits table.
- AB560: BAB00 Open; BBB90 RefreshPage; BC2F0 UpdateCursor; BC490 GetSelectedName; m_nameA holds states, m_nameB names. AB548: EDDC0 ShowHint. AB478: B8BC0 BuildTexts.
- AB5C8: Settings*/Meter* -> medals (text 2475, calculateddata.h); SetupMeter 0xFA4E0 = one pile of medals. AB540 (chat, PS2): C1630 SetOrientation; C1ED0 AddNewMessage; C21F0 CheckTextLengths; C1970 Prepare. AB4B8: "badge" -> missing-controller message; CreateEntry's `car` = controller number. AB570: D6320 ShowReward. AB4B0: C4170 Open.
- Open: AB598 D5DD0, AB510 EE710, AB508 BC4F0(sender?, date?, message), AB5C0 CB5F0; AB510 EEF50 -> PlacePrompt, its krCameraName* constants are the prompt's. AB550: EDA80 text with panel, EDAF0 text, EDC70 caption.
