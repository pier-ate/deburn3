# .CRT$XCU segmentation scripts (research snapshot)

Preserved from the subagent run that produced `config/xcu/*.csv` and `docs/research/xcu-segmentation.md`.
Run from the repo root; intermediate pickles go in `build/agent_xcu/`.

Order: `decode.py` → `canon.py` → (first-pass segmentation that wrote `segs1.pkl`, done ad hoc and **not
saved**) → `final_seg.py` → `blocks.py` / `produce.py`.

Because of the missing first-pass step, this isn't a turnkey pipeline. To regenerate, re-derive
`segs1.pkl` from the method in the doc (split where the opening constants `[0x3B191C]`, `[0x3B2108]`,
`[0x3B210C]` restart), or rewrite it as one script.
