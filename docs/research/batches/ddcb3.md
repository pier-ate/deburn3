ddcb3 report

va | size | status | attempts | note
0x000A3B30 | 0x10a | MATCH | 1 | GetCarClass: fallback `return *(volatile int *)&id` (ddc form; volatile only-matching form)
0x000A2AE0 | 0x137 | MATCH | 1 | SetRowBars: ddc body (per-arm CVec4 locals, .v copy in first two arms) + #pragma inline_depth(0) above the FUNCTION line, #pragma inline_depth() after
0x000A0EA0 | 0x35f | MATCH | 1 | UpdateBuddyDetailsPageMode: separate case 10 / case 12 arms (break to shared tail), no default
0x00093B60 | 0x3da | MATCH | 1 | PollDialog10: ddc body (FeSetPrompt for the prompt, if/else-if keyboard chain, locals declared at the top)
0x000AB520 | - | MATCH | 1 | C_vt_003AC0B8::Slot0: Back arm inlines the g_sfx back cue (m_backStarted/Play), not PlayFeBackSound
0x000A5AA0 | - | MATCH | 2 | PollTermsText (accept/decline poll): `MenuUp && ScrollUp` else-if arms; ((CFeWidget*)&m_w0D80)->Release()
0x0008DCA0 | - | MATCH | 1 | EaFormShow: FillBodyHead helper + body[6].m_04 = 0 after, Func_EF170(header, 240.0f, s->body), screen->IsFormValid()

TU: src/frontend/online/C_vt_003ABF34.cpp HEAD 30 -> now 33
TU: src/frontend/online/C_vt_003ABF94.cpp HEAD 25 -> now 26
TU: src/frontend/online/C_vt_003AC0B8.cpp HEAD 2 -> now 3
TU: src/frontend/online/C_vt_003AC0C0.cpp HEAD 11 -> now 12
TU: src/frontend/online/eatos.cpp HEAD 13 -> now 14
No previously matching function lost (checked against the baseline in build/agent_ddcb3/base.json).

Rules learnt:
- ddc's matching bodies were sometimes under stale NONMATCHING annotations; compare the body, not the annotation.
- No ddc D_ raw globals were needed: all bodies already used our named globals; unused D_ externs dropped.

Merge items: none (no header changes, no signature changes).
Proposed symbols.csv rows: none.
Split corrections: none.
Pack gaps: the pack lists ddc function bodies nowhere; the per-function ddc diff had to be extracted by hand (awk on FUNCTION lines).
