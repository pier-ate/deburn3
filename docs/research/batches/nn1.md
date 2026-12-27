# nn1: names for src/frontend and include/frontend (second round)

List: `build/names2/nn1.csv`, 273 rows (3 classes, 78 members, 41 methods, 8 functions, 101 globals and macros, 42 constants); 7 are "likely". Checked by script (`nn1_build.py`): old name there, new one free in class, bases, heirs and their bodies, or in the tree. Two rows are reported as clashing on purpose: `Func_CD7F0` (order, below) and `Func_76010` -> `Activate` (its own body calls the page's Activate). `CPlayerKey::m_32` is left to nn2's list. Nothing was built.

**How to apply**
- `CB3OnScreenKeyboardComponent::Prepare` -> `PrepareObjects` first, then `Func_CD7F0` -> `Prepare`.
- Rows with "(.bss)" can move data in the link. The `g_feScr_*` macros (heading.cpp, about 60) are better replaced by `&g_screenMgr.m_x`, which each row names.
- `CMenuItem::enabled` and `CB3VSelectComponent::SetItemDisabled` both said the opposite: rename them together. The method's parameter `disabled` then means "enabled" too.
- Outside my folders, because the front end is the evidence: `CInput`, `SGameOptions`, `CMusicPreset`, `CXNetLink`, `CLobbyClient`, `LobbyInfoT::m_ping` (a rank, not a ping), `g_recordsTrackId` and its neighbours.

**Wrong types and layouts**
- One record under several names: SMenuBody = COption = SEaEntry = COptionsItem; CFeFlashParams = SFlashDrawCtx; SEaDate = SEaAccount; SOnlineFilter = SLobbyFilter; CTitleCell = SSongRow.
- `CFeTallyObj::m_root` (now m_layerW) is a node pointer, not int. `SNetSlot::m_04` is `char name[16]`. `g_feBoardBars` holds sprite pointers, not char. `CB3CarViewComponent`: m_70 is a CVec4, m_b8 a random seed (2 ints), m_c4 a float.
- postevent's `CFeSpriteDef *spr` parameters are UTF-16 texts. `CIconCell::pivot` holds the size, m_18 the pivot. `SMenuHeader` is a CFeListPos with count and position crossed.
- `CB3AwardTextComponent::Init` is really the background's Init.

**Left as it is**
- Only cleared or only written: `CFeWidget::m_0B` (about 60 files, the biggest single item), CFeFade m_1f4, CB3BackgroundComponent m_68, CB3MenuFlowFSM m_968, CXNetLink m_18, SOnlineBoardRow m_04/m_28/m_29, eatos m_dd, friends list m_d48, satnav m_258/m_260/m_6fc/m_714/m_718, g_fe4A1D68, g_fe_55FC44, g_fe_57BD1E, g_fe_4A1D4C (always 0).
- Not provable: the pages at +0x37F4, +0xBC78 and +0xBC7C of CScreenMgr (C_vt_003ABE94, C_vt_003ABFFC and _2: empty or never shown), g_73B2A8, SOnlineBoardRow m_14 (its writer was not found), g_fe_467730 (two texts, also read as a list), SBoardStyle m_30.
- CModeCStates m_72/m_73 belong to the game modes. False positives of qualitymap: `m_fade`, `m_fe`, paddings, `g_k3A....`.

**Noticed in the code**
- `ApplyIncrease` of CB3OnlineCrashResultsPage is declared, never defined or used. `C_vt_003A9AEC` is a needless typedef of CChildGroup. g_fe_57198C / 5719D4 / 571A54 are second names of kr constants.
- `CLobbyClient::CancelRequest` (0x1BB020) returns the number of results; "Close" at 0x813B0 opens its page.
- `CB3CreditsComponent`'s `startInState3` sets m_nextLine, not a state.
